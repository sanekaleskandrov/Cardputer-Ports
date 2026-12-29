#!/usr/bin/env python3
"""Offline tests for mirror.py against a local fake GitHub API."""
import base64
import hashlib
import json
import os
import sys
import tempfile
import threading
import unittest
import urllib.parse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mirror

CHUNK = mirror.CHUNK


class FakeGitHub:
    def __init__(self):
        self.blobs = {}
        self.trees = {}
        self.commits = {}
        self.refs = {}
        self.counter = 0
        self.lock = threading.Lock()

    def new_sha(self, kind, body):
        with self.lock:
            self.counter += 1
            return hashlib.sha1(kind.encode() + json.dumps(body, sort_keys=True).encode() +
                                str(self.counter).encode()).hexdigest()

    def files_at(self, repo, commit):
        entry = self.commits.get(commit)
        return dict(self.trees[entry["tree"]]) if entry else {}


def make_handler(gh):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def send_json(self, code, payload):
            data = json.dumps(payload).encode()
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def body(self):
            length = int(self.headers.get("Content-Length", "0"))
            return json.loads(self.rfile.read(length)) if length else {}

        def do_GET(self):
            parsed = urllib.parse.urlparse(self.path)
            parts = parsed.path.strip("/").split("/")
            query = urllib.parse.parse_qs(parsed.query)
            if parts[:2] == ["repos", "owner"] or (len(parts) >= 3 and parts[0] == "repos"):
                repo = parts[1] + "/" + parts[2]
                rest = parts[3:]
                if not rest:
                    return self.send_json(200, {"default_branch": "main"})
                if rest[0] == "git" and rest[1] == "ref":
                    branch = "/".join(rest[3:])
                    sha = gh.refs.get((repo, branch))
                    if not sha:
                        return self.send_json(404, {"message": "Not Found"})
                    return self.send_json(200, {"object": {"sha": sha}})
                if rest[0] == "git" and rest[1] == "commits":
                    commit = gh.commits.get(rest[2])
                    if not commit:
                        return self.send_json(404, {"message": "Not Found"})
                    return self.send_json(200, {"sha": rest[2], "tree": {"sha": commit["tree"]}})
                if rest[0] == "git" and rest[1] == "trees":
                    tree = gh.trees.get(rest[2])
                    if tree is None:
                        return self.send_json(404, {"message": "Not Found"})
                    return self.send_json(200, {"truncated": False, "tree": [
                        {"path": path, "type": "blob", "sha": sha} for path, sha in sorted(tree.items())
                    ]})
                if rest[0] == "contents":
                    commit = query.get("ref", [""])[0]
                    path = "/".join(rest[1:])
                    sha = gh.files_at(repo, commit).get(path)
                    if not sha:
                        return self.send_json(404, {"message": "Not Found"})
                    data = gh.blobs[sha]
                    self.send_response(200)
                    self.send_header("Content-Type", "application/octet-stream")
                    self.send_header("Content-Length", str(len(data)))
                    self.end_headers()
                    return self.wfile.write(data)
                return self.send_json(404, {"message": "Not Found"})
            # raw.githubusercontent.com/<owner>/<repo>/<commit>/<path>
            repo = parts[0] + "/" + parts[1]
            commit = parts[2]
            path = "/".join(parts[3:])
            sha = gh.files_at(repo, commit).get(path)
            if not sha:
                return self.send_json(404, {"message": "Not Found"})
            data = gh.blobs[sha]
            self.send_response(200)
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_PUT(self):
            parts = urllib.parse.urlparse(self.path).path.strip("/").split("/")
            repo = parts[1] + "/" + parts[2]
            rest = parts[3:]
            body = self.body()
            if rest[0] == "contents" and not gh.commits:
                data = base64.b64decode(body["content"])
                blob = mirror.git_blob_sha(data)
                gh.blobs[blob] = data
                path = "/".join(rest[1:])
                files = {path: blob}
                tree = gh.new_sha("tree", sorted(files.items()))
                gh.trees[tree] = files
                commit = {"tree": tree, "parents": [], "message": body.get("message", "")}
                sha = gh.new_sha("commit", commit)
                gh.commits[sha] = commit
                gh.refs[(repo, "main")] = sha
                return self.send_json(201, {"commit": {"sha": sha}})
            return self.send_json(422, {"message": "sha not supplied"})

        def do_POST(self):
            parts = urllib.parse.urlparse(self.path).path.strip("/").split("/")
            repo = parts[1] + "/" + parts[2]
            rest = parts[3:]
            body = self.body()
            if not gh.commits and rest[:2] == ["git", "trees"]:
                return self.send_json(409, {"message": "Git Repository is empty."})
            if rest == ["git", "blobs"]:
                if not gh.commits:
                    return self.send_json(409, {"message": "Git Repository is empty."})
                data = base64.b64decode(body["content"])
                sha = mirror.git_blob_sha(data)
                gh.blobs[sha] = data
                return self.send_json(201, {"sha": sha})
            if rest == ["git", "trees"]:
                files = {}
                base = body.get("base_tree")
                if base:
                    files.update(gh.trees[base])
                for entry in body["tree"]:
                    files[entry["path"]] = entry["sha"]
                sha = gh.new_sha("tree", sorted(files.items()))
                gh.trees[sha] = files
                return self.send_json(201, {"sha": sha})
            if rest == ["git", "commits"]:
                commit = {"tree": body["tree"], "parents": body.get("parents", []),
                          "message": body.get("message", "")}
                sha = gh.new_sha("commit", commit)
                gh.commits[sha] = commit
                return self.send_json(201, {"sha": sha})
            if rest == ["git", "refs"]:
                ref = body["ref"]
                assert ref.startswith("refs/heads/")
                branch = ref[len("refs/heads/"):]
                gh.refs[(repo, branch)] = body["sha"]
                return self.send_json(201, {"ref": ref})
            return self.send_json(404, {"message": "Not Found"})

        def do_PATCH(self):
            parts = urllib.parse.urlparse(self.path).path.strip("/").split("/")
            repo = parts[1] + "/" + parts[2]
            rest = parts[3:]
            body = self.body()
            if rest[:2] == ["git", "refs"] and rest[2] == "heads":
                branch = "/".join(rest[3:])
                gh.refs[(repo, branch)] = body["sha"]
                return self.send_json(200, {"ref": "refs/heads/" + branch})
            return self.send_json(404, {"message": "Not Found"})

    return Handler


class MirrorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix="deckduo-mirror-test-")
        root = Path(cls.tmp.name)
        cls.source = root / "source"
        cls.source.mkdir()
        cls.small = bytes((i * 7) % 251 for i in range(4096))
        cls.large = bytes((i * 13) % 253 for i in range(CHUNK + 300))
        (cls.source / "SMALL.BIN").write_bytes(cls.small)
        (cls.source / "LARGE.BIN").write_bytes(cls.large)
        seed = b"\0" * 1024
        (cls.source / "SEED.SAV").write_bytes(seed)
        manifest_lines = [
            f"LARGE.BIN|{len(cls.large)}|{hashlib.sha256(cls.large).hexdigest()}|L",
            f"SEED.SAV|1024|{hashlib.sha256(seed).hexdigest()}|S",
            f"SMALL.BIN|{len(cls.small)}|{hashlib.sha256(cls.small).hexdigest()}|L",
        ]
        manifest = ("\n".join(manifest_lines) + "\n").encode("ascii")
        cls.pack_sha = hashlib.sha256(manifest).hexdigest()
        total = len(cls.large) + 1024 + len(cls.small)
        cls.catalog = root / "catalog"
        cls.catalog.mkdir()
        (cls.catalog / "DEMO.TXT").write_bytes(manifest)
        (cls.catalog / "index.txt").write_text(
            "DECK2\n"
            f"DEMO|DEMO GAME|1|4096|{'a' * 64}|DEMO|{total}|{cls.pack_sha}|{'b' * 64}|-\n",
            encoding="ascii")
        cls.gh = FakeGitHub()
        cls.server = ThreadingHTTPServer(("127.0.0.1", 0), make_handler(cls.gh))
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.base = f"http://127.0.0.1:{cls.server.server_port}"
        cls.saved = {key: os.environ.get(key) for key in ("DECKDUO_GITHUB_API", "DECKDUO_GITHUB_RAW")}
        os.environ["DECKDUO_GITHUB_API"] = cls.base
        os.environ["DECKDUO_GITHUB_RAW"] = cls.base

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        for key, value in cls.saved.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value
        cls.tmp.cleanup()

    def test_prepare_layout_and_chunks(self):
        out = Path(self.tmp.name) / "prepared"
        plan = mirror.stage_game("DEMO", self.source, out, self.catalog)
        target = out / "store" / "v2" / "DEMO"
        files = sorted(p.name for p in target.iterdir())
        self.assertEqual(files, ["LARGE.BIN.000", "LARGE.BIN.001", "SMALL.BIN"])
        self.assertEqual((target / "LARGE.BIN.000").stat().st_size, CHUNK)
        self.assertEqual((target / "LARGE.BIN.001").read_bytes(), self.large[CHUNK:])
        self.assertEqual((target / "SMALL.BIN").read_bytes(), self.small)
        self.assertEqual(plan["total"], len(self.large) + len(self.small))
        self.assertEqual(plan["pack_sha"], self.pack_sha)
        self.assertEqual(len(plan["files"]), 2)
        large = next(item for item in plan["files"] if item["name"] == "LARGE.BIN")
        self.assertEqual([p["path"] for p in large["parts"]], ["LARGE.BIN.000", "LARGE.BIN.001"])
        self.assertEqual([p["size"] for p in large["parts"]], [CHUNK, 300])
        self.assertTrue((out / "DEMO.mirror.json").is_file())

    def test_exact_chunk_boundary_is_single_file(self):
        self.assertEqual(mirror.part_names("A.BIN", CHUNK), [("A.BIN", CHUNK)])
        self.assertEqual(mirror.part_names("A.BIN", CHUNK + 1),
                         [("A.BIN.000", CHUNK), ("A.BIN.001", 1)])

    def test_rejects_bad_files(self):
        bad = Path(self.tmp.name) / "bad"
        bad.mkdir()
        (bad / "LARGE.BIN").write_bytes(self.large[:-1])
        (bad / "SMALL.BIN").write_bytes(self.small)
        with self.assertRaisesRegex(mirror.MirrorError, "size mismatch"):
            mirror.stage_game("DEMO", bad, Path(self.tmp.name) / "badout", self.catalog)
        (bad / "LARGE.BIN").write_bytes(self.large)
        (bad / "SMALL.BIN").write_bytes(self.small[:-1] + b"y")
        out = Path(self.tmp.name) / "badout2"
        with self.assertRaisesRegex(mirror.MirrorError, "SHA-256 mismatch"):
            mirror.stage_game("DEMO", bad, out, self.catalog)
        self.assertFalse((out / "store" / "v2" / "DEMO" / "SMALL.BIN").exists())

    def test_upload_verify_and_resume(self):
        token = "test-token"
        first = mirror.upload_game("DEMO", self.source, "owner/data", token, catalog=self.catalog)
        self.assertEqual(first["parts"], 3)
        self.assertEqual(first["uploaded"], 3)
        self.assertEqual(first["reused"], 0)
        self.assertEqual(first["source_line"], f"DEMO|{self.pack_sha}|owner/data/{first['commit']}")
        remote = self.gh.files_at("owner/data", first["commit"])
        self.assertEqual(sorted(remote), [
            ".deckduo-mirror",
            "store/v2/DEMO/LARGE.BIN.000", "store/v2/DEMO/LARGE.BIN.001", "store/v2/DEMO/SMALL.BIN"])
        self.assertEqual(len(self.gh.commits), 2)
        self.assertEqual(self.gh.blobs[remote["store/v2/DEMO/LARGE.BIN.001"]], self.large[CHUNK:])
        self.assertEqual(self.gh.refs[("owner/data", "main")], first["commit"])

        again = mirror.upload_game("DEMO", self.source, "owner/data", token, catalog=self.catalog)
        self.assertEqual(again["uploaded"], 0)
        self.assertEqual(again["reused"], 3)
        self.assertEqual(again["commit"], first["commit"])

        self.assertEqual(mirror.verify_remote("DEMO", "owner/data", first["commit"],
                                              catalog=self.catalog, progress=lambda line: None),
                         (2, len(self.large) + len(self.small)))
        self.assertEqual(mirror.verify_remote("DEMO", "owner/data", first["commit"], token=token,
                                              catalog=self.catalog, only=["small.bin"],
                                              progress=lambda line: None)[0], 1)

        tampered = "store/v2/DEMO/SMALL.BIN"
        original = self.gh.blobs[remote[tampered]]
        self.gh.blobs[remote[tampered]] = original[:-1] + b"z"
        with self.assertRaisesRegex(mirror.MirrorError, "SMALL.BIN"):
            mirror.verify_remote("DEMO", "owner/data", first["commit"], catalog=self.catalog,
                                 progress=lambda line: None)
        self.gh.blobs[remote[tampered]] = original
        with self.assertRaisesRegex(mirror.MirrorError, "HTTP 404"):
            mirror.verify_remote("DEMO", "owner/data", "0" * 40, catalog=self.catalog,
                                 progress=lambda line: None)

    def test_catalog_merges_adv_and_plus_rows(self):
        root = Path(self.tmp.name) / "merged-catalog"
        root.mkdir()
        row = "EXT{0}|EXT {0}|1|4096|{1}|EXT{0}|0|-|-|-".format(1, "a" * 64)
        row2 = "EXT{0}|EXT {0}|1|4096|{1}|EXT{0}|0|-|-|-".format(2, "b" * 64)
        (root / "index.txt").write_text("DECK2\n", encoding="ascii")
        (root / "adv.txt").write_text(row + "\n", encoding="ascii")
        (root / "plus.txt").write_text(row2 + "\n", encoding="ascii")
        rows = mirror.Catalog(root).index()
        self.assertEqual(sorted(rows), ["EXT1", "EXT2"])
        self.assertEqual(rows["EXT2"]["pack_sha"], "-")

    def test_config_file(self):
        config = Path(self.tmp.name) / "GITHUB.TXT"
        commit = "a" * 40
        mirror.write_config("owner/data", commit, None, config)
        self.assertEqual(config.read_bytes(), f"owner/data/{commit}\n".encode("ascii"))
        with self.assertRaisesRegex(mirror.MirrorError, "already exists"):
            mirror.write_config("owner/data", commit, None, config)
        token = "github_pat_" + "A" * 22 + "_" + "b" * 59
        mirror.write_config("owner/data", commit, token, config, force=True)
        self.assertEqual(config.read_bytes(),
                         f"owner/data/{commit}\n{token}\n".encode("ascii"))
        for bad in [("owner", commit), ("owner/data", "abc"), ("owner/../x", commit)]:
            with self.assertRaises(mirror.MirrorError):
                mirror.write_config(bad[0], bad[1], None, config, force=True)
        with self.assertRaisesRegex(mirror.MirrorError, "token"):
            mirror.write_config("owner/data", commit, "ghp_short", config, force=True)

    def test_manifest_rejects_duplicates_and_bad_names(self):
        with self.assertRaises(mirror.MirrorError):
            mirror.parse_manifest("A.BIN|1|" + "a" * 64 + "|L\nA.BIN|1|" + "a" * 64 + "|L\n")
        with self.assertRaises(mirror.MirrorError):
            mirror.parse_manifest("../A.BIN|1|" + "a" * 64 + "|L\n")


if __name__ == "__main__":
    unittest.main(verbosity=2)
