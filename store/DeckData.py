"""Serve only the local release files listed in the matching DeckDuo manifests."""
import argparse, hashlib, hmac, ipaddress, os, secrets, socket, zipfile
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit, parse_qs
out=Path(__file__).resolve().parent/'v2'
root=out.parent
archives={'SA-STATE':('SA2','SA-STATE-BinDeck.zip'),
          'BRM-RAM':('B3','BRM-Cardputer-ADV.zip')}

def private(host):
    ip=ipaddress.IPv4Address(host)
    return any(ip in ipaddress.ip_network(block) for block in
               ['10.0.0.0/8','192.168.0.0/16','172.16.0.0/12'])

def files():
    result={}
    for stem,(folder,path) in archives.items():
        archive=root/path
        if not archive.exists():continue
        with zipfile.ZipFile(archive) as z:
            paths={n.upper():n for n in z.namelist()}
            for row in (out/(stem+'.TXT')).read_text('ascii').splitlines():
                name,size,sha,mode=row.split('|')
                if mode not in ('L','S'):continue
                key=paths.get('GAMES/'+folder+'/'+name)
                if not key or z.getinfo(key).file_size!=int(size):continue
                # Only factory saves from the matching release, never user profiles.
                if mode=='S' and hashlib.sha256(z.read(key)).hexdigest()!=sha:continue
                result[stem+'/'+name]=(archive,key,int(size))
    return result

class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args):pass  # Never log the pairing key.
    def do_GET(self):
        parsed=urlsplit(self.path)
        secret,_,key=parsed.path[1:].partition('/')
        if not hmac.compare_digest(secret.encode(),self.server.key) or key not in self.server.assets:
            self.send_error(404);return
        archive,entry,size=self.server.assets[key]
        try:offset=int(parse_qs(parsed.query).get('at',['0'])[0])
        except ValueError:offset=-1
        if not 0<=offset<size:self.send_error(416);return
        try:
            with zipfile.ZipFile(archive) as z,z.open(entry) as src:
                self.send_response(200)
                self.send_header('Content-Length',str(size-offset))
                self.send_header('Content-Type','application/octet-stream')
                self.end_headers()
                src.seek(offset)
                while buf:=src.read(65536):self.wfile.write(buf)
        except (BrokenPipeError,ConnectionError):pass

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pair',type=Path,help='Cardputer microSD root, e.g. E:/')
    parser.add_argument('--host',help='private IPv4 of the PC')
    parser.add_argument('--auto',type=Path,help='pair once if needed, then serve')
    args=parser.parse_args()
    state=Path(os.environ['LOCALAPPDATA'])/'DeckDuo'/'pair.txt'
    if args.auto and not state.exists():
        if not (args.auto/'Firmware/DeckDuo.bin').is_file():
            raise SystemExit('First run: connect the Cardputer microSD in USB drive mode.')
        args.pair=args.auto
    if args.pair:
        if not (args.pair/'Firmware').is_dir():raise SystemExit('Missing /Firmware on microSD')
        ip=args.host
        if not ip:
            with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
                sock.connect(('192.0.2.1',9))
                ip=sock.getsockname()[0]
        if not private(ip):raise SystemExit('Specify --host with the PC LAN address')
        state.parent.mkdir(parents=True,exist_ok=True)
        target=args.pair/'DECKSHOP'
        target.mkdir(exist_ok=True)
        value=ip+' '+secrets.token_hex(16)
        state.write_text(value,'ascii')
        (target/'LOCAL.TXT').write_text(value,'ascii')
        print('Paired. Eject microSD and start DeckDuo.')
    if not state.exists():raise SystemExit('First run: python DeckData.py --pair E:/')
    ip,token=state.read_text('ascii').strip().split()
    if not private(ip):raise SystemExit('Invalid LAN address')
    with ThreadingHTTPServer((ip,43821),Handler) as server:
        server.assets=files()
        if not server.assets:raise SystemExit('No matching game ZIPs found.')
        server.key=token.encode()
        print('DeckData:',len(server.assets),'files on',ip,'- Ctrl+C to stop',flush=True)
        server.serve_forever()

if __name__=='__main__':main()
