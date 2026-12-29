"""Serve only the local release files listed in the matching DeckDuo manifests."""
import argparse, hashlib, hmac, ipaddress, os, secrets, socket, zipfile, re, time
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit, parse_qs
out=Path(__file__).resolve().parent/'v2'
root=out.parent
archives={'SA-STATE':('SA2','SA-STATE-BinDeck.zip'),
          'BRM-RAM':('B3','BRM-Cardputer-ADV.zip'),
          'VC3D':('VC',('reVC-ADV-BinDeck.zip','VC3D-BinDeck-Update.zip'))}

def private(host):
    ip=ipaddress.IPv4Address(host)
    return any(ip in ipaddress.ip_network(block) for block in
               ['10.0.0.0/8','192.168.0.0/16','172.16.0.0/12'])

def files():
    result={}
    for stem,(folder,paths) in archives.items():
        for path in (paths if isinstance(paths,tuple) else (paths,)):
            archive=root/path
            if not archive.exists():continue
            with zipfile.ZipFile(archive) as z:
                names={n.upper():n for n in z.namelist()}
                for row in (out/(stem+'.TXT')).read_text('ascii').splitlines():
                    name,size,sha,mode=row.split('|')
                    if mode not in ('L','S'):continue
                    key=names.get('GAMES/'+folder+'/'+name)
                    if not key or z.getinfo(key).file_size!=int(size):continue
                    if mode=='S' and hashlib.sha256(z.read(key)).hexdigest()!=sha:continue
                    result[stem+'/'+name]=(archive,key,int(size))
    return result

def pair_wifi(ip,token):
    # The card broadcasts only a random request ID. The credential goes to
    # the confirmed sender by unicast, never in the broadcast or console.
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as udp:
        udp.bind(('',43822))
        udp.settimeout(1)
        print('Open Game Store, press P, then enter the code shown on the Cardputer.',flush=True)
        end=time.monotonic()+300
        while time.monotonic()<end:
            try:msg,peer=udp.recvfrom(128)
            except socket.timeout:continue
            if not private(peer[0]) or not re.fullmatch(rb'DECKPAIR1 [0-9a-f]{24}',msg):continue
            with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as route:
                route.connect(peer)
                if route.getsockname()[0]!=ip:continue
            code=f'{int(msg[-8:],16)%1000000:06}'
            typed=input('Code on device (6 digits): ').strip()
            if not hmac.compare_digest(code.encode(),typed.encode()):raise SystemExit('Wrong code. Run again.')
            udp.settimeout(5)
            reply=msg+b' '+token.encode()
            limit=time.monotonic()+6
            while time.monotonic()<limit:
                udp.sendto(reply,peer)
                try:data,sender=udp.recvfrom(128)
                except socket.timeout:break
                if sender==peer and data==msg+b' OK':return
            raise SystemExit('Pairing timed out. Run again.')
        raise SystemExit('No device. Check Wi-Fi and UDP 43822.')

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
    parser.add_argument('--wifi',action='store_true',help='pair over Wi-Fi, without USB')
    args=parser.parse_args()
    state=Path(os.environ['LOCALAPPDATA'])/'DeckDuo'/'pair.txt'
    assets=files()
    if not assets:raise SystemExit('No matching game ZIPs found.')
    for stem in archives:
        count=sum(k.startswith(stem+'/') for k in assets)
        if count:print(stem,count,'of',len((out/(stem+'.TXT')).read_text('ascii').splitlines()),'files')
    if args.auto and not state.exists() and (args.auto/'Firmware/DeckDuo.bin').is_file():
        args.pair=args.auto
    if args.pair or args.wifi or not state.exists():
        ip=args.host
        if not ip:
            with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
                sock.connect(('192.0.2.1',9))
                ip=sock.getsockname()[0]
        if not private(ip):raise SystemExit('Specify --host with the PC LAN address')
        state.parent.mkdir(parents=True,exist_ok=True)
        token=secrets.token_hex(16)
        value=ip+' '+token
        if args.pair:
            if not (args.pair/'Firmware').is_dir():raise SystemExit('Missing /Firmware on microSD')
            target=args.pair/'DECKSHOP'
            target.mkdir(exist_ok=True)
            (target/'LOCAL.TXT').write_text(value,'ascii')
            print('Paired. Eject microSD and start DeckDuo.')
        else:
            pair_wifi(ip,token)
            print('Paired over Wi-Fi.')
        state.write_text(value,'ascii')
    ip,token=state.read_text('ascii').strip().split()
    if not private(ip):raise SystemExit('Invalid LAN address')
    with ThreadingHTTPServer((ip,43821),Handler) as server:
        server.assets=assets
        server.key=token.encode()
        print('DeckData:',len(server.assets),'files on',ip,'- Ctrl+C to stop',flush=True)
        server.serve_forever()

if __name__=='__main__':main()
