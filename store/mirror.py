#!/usr/bin/env python3
"""Prepare, upload and verify a DeckDuo microSD data mirror on GitHub.

The firmware reads store/v2/<GAME>/<FILE> at a pinned commit. Files larger
than 8 MiB use fixed-size .000, .001, ... parts; this tool creates exactly
that layout from the published manifest. Only files you are allowed to
redistribute should be uploaded to a repository.
"""
import argparse
import base64
import concurrent.futures
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

CHUNK = 8 * 1024 * 1024
MAX_PARTS = 1000
CATALOG = "https://raw.githubusercontent.com/sanekaleskandrov/Cardputer-Ports/main/store/v2/"
API = "https://api.github.com"
RAW = "https://raw.githubusercontent.com"
SAFE_NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.-]{0,23}$")
REPO_NAME = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")
COMMIT = re.compile(r"^[0-9a-f]{40}$")


class MirrorError(Exception):
    pass


def api_base():
    return os.environ.get("DECKDUO_GITHUB_API", API).rstrip("/")


def raw_base():
    return os.environ.get("DECKDUO_GITHUB_RAW", RAW).rstrip("/")


def fetch_bytes(location, limit=4 * 1024 * 1024):
    with urllib.request.urlopen(location, timeout=60) as res:
        if res.status != 200:
            raise MirrorError(f"HTTP {res.status}: {location}")
        data = res.read(limit + 1)
    if len(data) > limit:
        raise MirrorError(f"response too large: {location}")
    return data


class Catalog:
    def __init__(self, location):
        location = str(location)
        self.location = location
        if location.startswith(("http://", "https://")):
            self.url = location if location.endswith("/") else location + "/"
            self.dir = None
        else:
            self.url = None
            self.dir = Path(location)

    def raw(self, name, limit=4 * 1024 * 1024):
        if self.dir is not None:
            path = self.dir / name
            data = path.read_bytes()
            if len(data) > limit:
                raise MirrorError(f"catalogue entry too large: {name}")
            return data
        return fetch_bytes(urllib.parse.urljoin(self.url, urllib.parse.quote(name)), limit)

    def optional_raw(self, name, limit=4 * 1024 * 1024):
        if self.dir is not None:
            path = self.dir / name
            if not path.exists():
                return None
            data = path.read_bytes()
            if len(data) > limit:
                raise MirrorError(f"catalogue entry too large: {name}")
            return data
        try:
            return fetch_bytes(urllib.parse.urljoin(self.url, urllib.parse.quote(name)), limit)
        except urllib.error.HTTPError as error:
            if error.code == 404:
                error.close()
                return None
            raise

    def index(self):
        rows = {}
        for name, required in (("index.txt", True), ("adv.txt", False), ("plus.txt", False)):
            data = self.raw(name) if required else self.optional_raw(name)
            if data is None:
                continue
            lines = data.decode("ascii").splitlines()
            if required and (not lines or lines[0] != "DECK2"):
                raise MirrorError(f"bad catalogue header: {name}")
            for line in lines[1:] if required else lines:
                if not line.strip():
                    continue
                fields = line.split("|")
                if len(fields) != 10:
                    raise MirrorError("bad catalogue row")
                rows[fields[0]] = dict(
                    stem=fields[0], title=fields[1], revision=fields[2],
                    app_bytes=int(fields[3]), app_sha=fields[4], folder=fields[5],
                    data_bytes=int(fields[6]), pack_sha=fields[7],
                    prior_sha=fields[8], source=fields[9],
                )
        return rows


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def git_blob_sha(data):
    return hashlib.sha1(b"blob %d\x00" % len(data) + data).hexdigest()


def parse_manifest(text):
    parts = []
    for line in text.splitlines():
        if not line.strip():
            continue
        fields = line.split("|")
        if len(fields) != 4:
            raise MirrorError(f"bad manifest row: {line!r}")
        name = fields[0]
        if not SAFE_NAME.match(name) or name in (".", ".."):
            raise MirrorError(f"unsafe file name: {name!r}")
        try:
            size = int(fields[1])
        except ValueError:
            raise MirrorError(f"bad file size for {name}") from None
        if size <= 0:
            raise MirrorError(f"empty file not allowed: {name}")
        if not re.fullmatch(r"[0-9a-f]{64}", fields[2]):
            raise MirrorError(f"bad SHA-256 for {name}")
        if fields[3] not in ("G", "L", "S"):
            raise MirrorError(f"bad file mode for {name}")
        parts.append(dict(name=name, size=size, sha256=fields[2], mode=fields[3]))
    names = [p["name"] for p in parts]
    if len(set(names)) != len(names):
        raise MirrorError("duplicate file names in manifest")
    return parts


def load_game(game, catalog_location):
    if not re.fullmatch(r"[A-Za-z0-9-]+", game):
        raise MirrorError(f"bad game id: {game!r}")
    catalog = Catalog(catalog_location)
    rows = catalog.index()
    manifest_path = game + ".TXT"
    if game not in rows:
        live = catalog.optional_raw("live/catalog-data.txt", limit=64 * 1024)
        if live:
            header, *lines = live.decode("ascii").splitlines()
            if header != "DECK3":
                raise MirrorError("bad live catalogue header")
            for line in lines:
                fields = line.split("|")
                if len(fields) != 12:
                    raise MirrorError("bad live catalogue row")
                if fields[0] == game and fields[10] == "N":
                    rows[game] = dict(zip(
                        ("stem","title","revision","app_bytes","app_sha","folder",
                         "data_bytes","pack_sha","prior_sha","source"), fields))
                    rows[game]["app_bytes"] = int(fields[3])
                    rows[game]["data_bytes"] = int(fields[6])
                    manifest_path = "live/" + manifest_path
                    break
    if game not in rows:
        raise MirrorError(f"{game} is not in the catalogue")
    row = rows[game]
    manifest = catalog.raw(manifest_path, limit=64 * 1024)
    if hashlib.sha256(manifest).hexdigest() != row["pack_sha"]:
        raise MirrorError("manifest SHA-256 does not match index.txt")
    parts = parse_manifest(manifest.decode("ascii"))
    if sum(p["size"] for p in parts) != row["data_bytes"]:
        raise MirrorError("manifest total does not match index.txt")
    return row, parts


def part_names(name, size):
    if size <= CHUNK:
        return [(name, size)]
    count = (size + CHUNK - 1) // CHUNK
    if count > MAX_PARTS:
        raise MirrorError(f"{name} needs {count} parts; firmware supports {MAX_PARTS}")
    return [(f"{name}.{index:03d}", min(CHUNK, size - index * CHUNK)) for index in range(count)]


def stage_game(game, source_dir, out_dir, catalog_location):
    """Verify source files against L rows and write the firmware layout."""
    row, manifest = load_game(game, catalog_location)
    selected = [item for item in manifest if item["mode"] == "L"]
    if not selected:
        raise MirrorError(f"{game} has no separately supplied L files")
    source_dir = Path(source_dir)
    if not source_dir.is_dir():
        raise MirrorError(f"source directory not found: {source_dir}")
    out_dir = Path(out_dir)
    target = out_dir / "store" / "v2" / game
    target.mkdir(parents=True, exist_ok=True)
    files = []
    total = 0
    for item in selected:
        source = source_dir / item["name"]
        if not source.is_file():
            raise MirrorError(f"missing source file: {item['name']}")
        if source.stat().st_size != item["size"]:
            raise MirrorError(f"size mismatch: {item['name']} is {source.stat().st_size}, expected {item['size']}")
        parts = []
        try:
            with open(source, "rb") as handle:
                whole = hashlib.sha256()
                for part_name, part_size in part_names(item["name"], item["size"]):
                    part_hash = hashlib.sha256()
                    remaining = part_size
                    destination = target / part_name
                    with open(destination, "wb") as out:
                        while remaining:
                            block = handle.read(min(1024 * 1024, remaining))
                            if not block:
                                break
                            whole.update(block)
                            part_hash.update(block)
                            out.write(block)
                            remaining -= len(block)
                    if remaining:
                        raise MirrorError(f"short read: {item['name']}")
                    parts.append(dict(path=part_name, size=part_size, sha256=part_hash.hexdigest()))
            if whole.hexdigest() != item["sha256"]:
                raise MirrorError(f"SHA-256 mismatch: {item['name']}")
        except Exception:
            for part in parts:
                (target / part["path"]).unlink(missing_ok=True)
            for part_name, _ in part_names(item["name"], item["size"]):
                (target / part_name).unlink(missing_ok=True)
            raise
        total += item["size"]
        files.append(dict(name=item["name"], size=item["size"], sha256=item["sha256"], parts=parts))
    plan = dict(game=game, pack_sha=row["pack_sha"], source_dir=str(out_dir), total=total, files=files)
    (out_dir / f"{game}.mirror.json").write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
    return plan


def api_call(method, path, token=None, body=None, expect=(200, 201), allow=()):
    url = api_base() + path
    payload = None if body is None else json.dumps(body).encode("utf-8")
    headers = {
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "DeckDuo-Mirror/1",
    }
    if payload is not None:
        headers["Content-Type"] = "application/json"
    if token:
        headers["Authorization"] = "Bearer " + token
    for attempt in range(4):
        request = urllib.request.Request(url, data=payload, headers=headers, method=method)
        try:
            with urllib.request.urlopen(request, timeout=120) as response:
                data = response.read()
                if response.status not in expect:
                    raise MirrorError(f"GitHub {method} {path}: HTTP {response.status}")
                return json.loads(data) if data else {}
        except urllib.error.HTTPError as error:
            if error.code in allow:
                error.close()
                return None
            detail = error.read(300).decode("utf-8", "replace")
            error.close()
            if error.code in (429, 500, 502, 503, 504) and attempt < 3:
                time.sleep(1.5 ** attempt)
                continue
            raise MirrorError(f"GitHub {method} {path}: HTTP {error.code} {detail}") from None
        except (urllib.error.URLError, TimeoutError, ConnectionError) as error:
            if attempt < 3:
                time.sleep(1.5 ** attempt)
                continue
            raise MirrorError(f"GitHub {method} {path}: {error}") from None
    raise MirrorError(f"GitHub {method} {path}: retries exhausted")


def upload_blob(repo, token, path, expected_sha, existing):
    if existing.get(path) == expected_sha:
        return expected_sha, False
    content = base64.b64encode(Path(path).read_bytes()).decode("ascii")
    result = api_call("POST", f"/repos/{repo}/git/blobs", token,
                      {"content": content, "encoding": "base64"}, expect=(201,))
    return result["sha"], True


def upload_game(game, source_dir, repo, token, branch=None, message=None, catalog=CATALOG):
    if not REPO_NAME.match(repo):
        raise MirrorError(f"bad repository: {repo!r} (expected owner/name)")
    if not token:
        raise MirrorError("a GitHub token is required for upload")
    with tempfile.TemporaryDirectory(prefix="deckduo-mirror-") as tmp:
        plan = stage_game(game, source_dir, tmp, catalog)
        base_path = Path(tmp) / "store" / "v2" / game
        info = api_call("GET", f"/repos/{repo}", token)
        default_branch = info.get("default_branch") or "main"
        branch = branch or default_branch
        if not re.fullmatch(r"[A-Za-z0-9._/-]+", branch) or ".." in branch:
            raise MirrorError(f"bad branch: {branch!r}")
        for attempt in range(3):
            ref = api_call("GET", f"/repos/{repo}/git/ref/heads/{branch}", token,
                           allow=(404, 409))
            new_branch = False
            if ref is None:
                base_ref = None
                if branch != default_branch:
                    base_ref = api_call("GET", f"/repos/{repo}/git/ref/heads/{default_branch}", token,
                                        allow=(404, 409))
                if base_ref is not None:
                    ref = base_ref
                    new_branch = True
                else:
                    # Git Data API refuses empty repositories; the contents API
                    # creates the first commit, then blobs work normally.
                    marker = base64.b64encode(b"DeckDuo data mirror\n").decode("ascii")
                    api_call("PUT", f"/repos/{repo}/contents/.deckduo-mirror", token,
                             {"message": "Initialize DeckDuo data mirror", "content": marker},
                             expect=(200, 201))
                    root_ref = api_call("GET", f"/repos/{repo}/git/ref/heads/{default_branch}", token)
                    if branch != default_branch:
                        api_call("POST", f"/repos/{repo}/git/refs", token,
                                 {"ref": f"refs/heads/{branch}", "sha": root_ref["object"]["sha"]},
                                 expect=(201,))
                    ref = root_ref
            head = ref["object"]["sha"]
            commit = api_call("GET", f"/repos/{repo}/git/commits/{head}", token)
            tree_sha = commit["tree"]["sha"]
            listing = api_call("GET", f"/repos/{repo}/git/trees/{tree_sha}?recursive=1", token)
            existing = {}
            if not listing.get("truncated"):
                existing = {entry["path"]: entry["sha"] for entry in listing.get("tree", [])
                            if entry.get("type") == "blob"}
            uploads = []
            for item in plan["files"]:
                for part in item["parts"]:
                    path = f"store/v2/{game}/{part['path']}"
                    local = base_path / part["path"]
                    uploads.append((local, path, git_blob_sha(local.read_bytes())))
            pending = []
            reuse = 0
            for local, path, blob_sha in uploads:
                if existing.get(path) == blob_sha:
                    reuse += 1
                else:
                    pending.append((local, path, blob_sha))
            if not pending and not new_branch:
                return dict(repo=repo, branch=branch, commit=head, files=len(plan["files"]),
                            parts=len(uploads), uploaded=0, reused=len(uploads),
                            total=plan["total"], pack_sha=plan["pack_sha"],
                            source_line=f"{game}|{plan['pack_sha']}|{repo}/{head}")
            entries = []
            uploaded = 0
            with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
                futures = {pool.submit(upload_blob, repo, token, str(local), blob_sha, existing): path
                           for local, path, blob_sha in pending}
                for future in concurrent.futures.as_completed(futures):
                    try:
                        sha, fresh = future.result()
                    except Exception:
                        for other in futures:
                            other.cancel()
                        raise
                    entries.append(dict(path=futures[future], mode="100644", type="blob", sha=sha))
                    uploaded += int(fresh)
            tree_body = {"tree": entries}
            if tree_sha:
                tree_body["base_tree"] = tree_sha
            new_tree = api_call("POST", f"/repos/{repo}/git/trees", token, tree_body, expect=(201,))
            commit_body = {
                "message": message or f"Add {game} DeckDuo data ({len(plan['files'])} files)",
                "tree": new_tree["sha"],
                "parents": [head],
            }
            new_commit = api_call("POST", f"/repos/{repo}/git/commits", token, commit_body, expect=(201,))
            sha = new_commit["sha"]
            if new_branch:
                result = api_call("POST", f"/repos/{repo}/git/refs", token,
                                  {"ref": f"refs/heads/{branch}", "sha": sha},
                                  expect=(201,), allow=(422,))
            else:
                result = api_call("PATCH", f"/repos/{repo}/git/refs/heads/{branch}", token,
                                  {"sha": sha, "force": False}, expect=(200,), allow=(422,))
            if result is not None:
                return dict(repo=repo, branch=branch, commit=sha, files=len(plan["files"]),
                            parts=len(uploads), uploaded=uploaded, reused=reuse,
                            total=plan["total"], pack_sha=plan["pack_sha"],
                            source_line=f"{game}|{plan['pack_sha']}|{repo}/{sha}")
            if attempt == 2:
                break
        raise MirrorError("branch moved during upload; run the command again")


def remote_reader(repo, commit, path, token=None):
    if token:
        base = api_base()
        url = f"{base}/repos/{repo}/contents/{urllib.parse.quote(path)}?ref={commit}"
        headers = {"Accept": "application/vnd.github.raw+json", "User-Agent": "DeckDuo-Mirror/1",
                   "Authorization": "Bearer " + token}
    else:
        url = f"{raw_base()}/{repo}/{commit}/{urllib.parse.quote(path)}"
        headers = {"User-Agent": "DeckDuo-Mirror/1"}
    request = urllib.request.Request(url, headers=headers)
    return urllib.request.urlopen(request, timeout=120)


def verify_remote(game, repo, commit, token=None, catalog=CATALOG, only=None, progress=print):
    if not REPO_NAME.match(repo):
        raise MirrorError(f"bad repository: {repo!r}")
    if not COMMIT.match(commit):
        raise MirrorError("commit must be a 40-character lowercase hex SHA")
    _, manifest = load_game(game, catalog)
    selected = [item for item in manifest if item["mode"] == "L"]
    if only:
        wanted = {name.upper() for name in only}
        selected = [item for item in selected if item["name"] in wanted]
        if not selected:
            raise MirrorError("no matching L files")
    checked = 0
    total = 0
    for item in selected:
        whole = hashlib.sha256()
        size = 0
        for part_name, part_size in part_names(item["name"], item["size"]):
            path = f"store/v2/{game}/{part_name}"
            try:
                with remote_reader(repo, commit, path, token) as response:
                    got = 0
                    while True:
                        block = response.read(256 * 1024)
                        if not block:
                            break
                        got += len(block)
                        if got > part_size:
                            raise MirrorError(f"{part_name}: larger than the firmware allows")
                        whole.update(block)
            except urllib.error.HTTPError as error:
                code = error.code
                error.close()
                raise MirrorError(f"{path}: HTTP {code}") from None
            except urllib.error.URLError as error:
                raise MirrorError(f"{path}: {error}") from None
            if got != part_size:
                raise MirrorError(f"{path}: got {got} bytes, expected {part_size}")
            size += got
        if size != item["size"] or whole.hexdigest() != item["sha256"]:
            raise MirrorError(f"{item['name']}: SHA-256 mismatch on GitHub")
        checked += 1
        total += size
        progress(f"OK  {item['name']}  {size} bytes  {item['sha256'][:16]}")
    progress(f"Verified {checked} files, {total} bytes at {repo}@{commit}")
    return checked, total


def write_config(repo, commit, token, out_path, force=False):
    if not REPO_NAME.match(repo):
        raise MirrorError(f"bad repository: {repo!r}")
    if not COMMIT.match(commit):
        raise MirrorError("commit must be a 40-character lowercase hex SHA")
    if token is not None and (not re.fullmatch(r"github_pat_[A-Za-z0-9_]{20,110}", token)):
        raise MirrorError("token must be a fine-grained github_pat_... token")
    path = Path(out_path)
    if path.exists() and not force:
        raise MirrorError(f"{path} already exists; use --force to replace it")
    lines = [f"{repo}/{commit}\n"]
    if token:
        lines.append(token + "\n")
    data = "".join(lines).encode("ascii")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return path


def token_from_env(name):
    token = os.environ.get(name, "").strip()
    if not token:
        raise MirrorError(f"environment variable {name} is not set")
    return token


def summarize(plan):
    parts = sum(len(item["parts"]) for item in plan["files"])
    split = [item["name"] for item in plan["files"] if len(item["parts"]) > 1]
    return f"{len(plan['files'])} files ({parts} objects, {plan['total']} bytes, {len(split)} split into 8 MiB parts)"


def main(argv=None):
    parser = argparse.ArgumentParser(description="DeckDuo GitHub data mirror utility")
    parser.add_argument("--catalog", default=os.environ.get("DECKDUO_CATALOG", CATALOG),
                        help="local store/v2 folder or HTTPS URL of the published catalogue")
    sub = parser.add_subparsers(dest="command", required=True)
    prepare = sub.add_parser("prepare", help="verify files and build the chunked layout locally")
    prepare.add_argument("game")
    prepare.add_argument("source_dir")
    prepare.add_argument("--out", required=True)
    upload = sub.add_parser("upload", help="upload verified files to GitHub in one commit")
    upload.add_argument("game")
    upload.add_argument("source_dir")
    upload.add_argument("--repo", required=True, help="owner/name")
    upload.add_argument("--branch")
    upload.add_argument("--message")
    upload.add_argument("--token-env", default="GITHUB_TOKEN")
    upload.add_argument("--dry-run", action="store_true")
    check = sub.add_parser("check", help="download objects from GitHub and verify them")
    check.add_argument("game")
    check.add_argument("--repo", required=True)
    check.add_argument("--commit", required=True)
    check.add_argument("--token-env", default="GITHUB_TOKEN")
    check.add_argument("--files", nargs="*", help="limit to these L file names")
    config = sub.add_parser("config", help="write /DECKSHOP/GITHUB.TXT for a microSD")
    config.add_argument("repo")
    config.add_argument("commit")
    config.add_argument("--out", required=True)
    config.add_argument("--token-env", default="GITHUB_TOKEN")
    config.add_argument("--force", action="store_true")
    args = parser.parse_args(argv)

    if args.command == "prepare":
        plan = stage_game(args.game, args.source_dir, args.out, args.catalog)
        print(f"Prepared {args.game}: {summarize(plan)}")
        print(f"Layout: {Path(args.out) / 'store' / 'v2' / args.game}")
        return 0
    if args.command == "upload":
        if args.dry_run:
            with tempfile.TemporaryDirectory(prefix="deckduo-mirror-") as tmp:
                plan = stage_game(args.game, args.source_dir, tmp, args.catalog)
            print(f"Dry run {args.game}: {summarize(plan)}")
            print(f"Destination: {args.repo}/store/v2/{args.game}/ at commit; no network access used")
            return 0
        token = token_from_env(args.token_env)
        result = upload_game(args.game, args.source_dir, args.repo, token, branch=args.branch,
                             message=args.message, catalog=args.catalog)
        print(f"Uploaded {args.game} to {result['repo']}@{result['commit']} on {result['branch']}")
        print(f"Objects: {result['parts']} total, {result['uploaded']} sent, {result['reused']} already on GitHub")
        print(f"Shared source line (for sources.txt): {result['source_line']}")
        print(f"SD config: python mirror.py config {args.repo} {result['commit']} --out <card>/DECKSHOP/GITHUB.TXT")
        return 0
    if args.command == "check":
        token = os.environ.get(args.token_env, "").strip() or None
        verify_remote(args.game, args.repo, args.commit, token=token, catalog=args.catalog,
                      only=args.files)
        return 0
    if args.command == "config":
        token = os.environ.get(args.token_env, "").strip() or None
        path = write_config(args.repo, args.commit, token, args.out, force=args.force)
        print(f"Wrote {path}. Keep this file private: it may contain a plaintext token.")
        return 0
    return 2


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except MirrorError as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
