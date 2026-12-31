"""Windows Steam companion. Query only explicitly trusted CS 1.6 endpoints."""
import ipaddress
import os
import re
import socket
import struct
import time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

STOCK = frozenset("""
de_dust2 de_dust de_inferno de_aztec de_nuke de_train de_vertigo de_piranesi
de_chateau de_storm de_airstrip de_cbble de_prodigy de_survivor de_torn
cs_office cs_italy cs_assault cs_747 cs_backalley cs_estate cs_militia
cs_siege cs_havana as_oilrig
""".split())
HEADER = b'\xff'*4
INFO = b'TSource Engine Query\0'
MOD = re.compile(r'amx|metamod|reapi|regamedll|rehlds|reunion|rechecker|dproto|podbot|yapb|'
                 r'zomb|зомб|surf|warcraft|gungame|deathmatch|пушки|лазер|джайл|jail|'
                 r'\b(?:csdm|dm|zm|vip|gg|wc3|hns|bhop|kz|respawn|paintball)\b',re.I)
RULES = frozenset("""
allow_spectators coop deathmatch decalfrequency edgefriction humans_join_team pausable
max_queries_sec max_queries_sec_global max_queries_window
mp_timelimit mp_flashlight mp_fadetoblack mp_fragsleft mp_timeleft mp_friendlyfire
mp_allowmonsters mp_roundtime mp_buytime mp_freezetime mp_c4timer mp_ghostfrequency
mp_autokick mp_limitteams mp_autoteambalance mp_tkpunish mp_hostagepenalty
mp_mirrordamage mp_logmessages mp_forcecamera mp_forcechasecam mp_mapvoteratio
mp_logdetail mp_startmoney mp_maxrounds mp_winlimit mp_windifference mp_playerid
mp_chattime mp_kickpercent mp_consistency mp_footsteps mp_falldamage mp_weaponstay
sv_accelerate sv_aim sv_airaccelerate sv_allowdownload sv_allowupload sv_alltalk
sv_bounce sv_cheats sv_clienttrace sv_contact sv_downloadurl sv_friction sv_gravity
sv_lan sv_logblocks sv_maxrate sv_maxspeed sv_maxupdaterate sv_minrate sv_minupdaterate
sv_password sv_proxies sv_region sv_restart sv_restartround sv_stepsize sv_stopspeed
sv_uploadmax sv_voiceenable sv_wateraccelerate sv_waterfriction sv_enableoldqueries
""".split())

def endpoint(text):
    ip, _, port = text.strip().partition(':')
    addr = ipaddress.IPv4Address(ip)
    if not addr.is_global or addr.is_multicast or addr.is_reserved or not re.fullmatch('[0-9]{1,5}',port):
        raise ValueError('IP:port')
    if not 1 <= int(port) <= 65535:
        raise ValueError('port')
    return str(addr), int(port)

class Packet:
    def __init__(self,data):
        self.data = data
        self.at = 0

    def take(self,n):
        self.at += n
        if self.at > len(self.data):
            raise ValueError('short packet')
        return self.data[self.at-n:self.at]

    def string(self):
        n = self.data.index(0,self.at)-self.at
        raw = self.take(n+1)[:-1]
        try:
            return raw.decode('utf8')
        except UnicodeDecodeError:
            return raw.decode('cp1251','replace')

def check_info(data):
    p = Packet(data)
    if p.take(2) != b'I\x30':
        raise ValueError('not protocol 48')
    name, level, folder, game = [p.string() for _ in range(4)]
    app, players, limit, bots, kind, _, password, _ = struct.unpack('<H7B',p.take(9))
    version = p.string()
    if (app!=10 or folder!='cstrike' or game!='Counter-Strike' or level not in STOCK
            or kind!=ord('d') or password or not 0<=players<=limit<=32 or not limit or bots
            or not name.strip() or MOD.search(name) or not version.startswith('1.1.2.')):
        raise ValueError('not stock CS')
    if p.at<len(data):
        flags = p.take(1)[0]
        if flags&0x80:p.take(2)
        if flags&0x10:p.take(8)
        if flags&0x40:
            p.take(2)
            p.string()
        if flags&0x20 and p.string().strip():
            raise ValueError('custom tags')
        if flags&1 and int.from_bytes(p.take(8),'little')!=10:
            raise ValueError('custom game')
        if flags&0x0e or p.at!=len(data):
            raise ValueError('unknown extension')
    return ''.join(c for c in name if c.isprintable())[:72],level,players,limit

def check_rules(data):
    p = Packet(data)
    if p.take(1)!=b'E':
        raise ValueError('rules unavailable')
    n = int.from_bytes(p.take(2),'little')
    if not 1<=n<=512:
        raise ValueError('invalid rules')
    rules = {}
    for _ in range(n):
        k,v=p.string().lower(),p.string()
        if k not in RULES or k in rules or MOD.search(v):
            raise ValueError('extra rule')
        rules[k]=v
    for k in ('mp_roundtime','mp_freezetime','mp_c4timer'):
        if k not in rules or not re.fullmatch(r'\d+(?:\.\d+)?',rules[k]):
            raise ValueError('missing stock rules')
    for k,v in {'sv_cheats':0,'sv_lan':0,'sv_gravity':800,'sv_maxspeed':320}.items():
        if k in rules and float(rules[k])!=v:
            raise ValueError('modified gameplay')
    if p.at!=len(data):
        raise ValueError('trailing rules')

def receive(sock):
    # GoldSrc split response: request id, then one packed index/count byte.
    parts={}
    ident=None
    for _ in range(15):
        data=sock.recv(4096)
        if data.startswith(HEADER) and not parts:
            return data[4:]
        if len(data)<10 or data[:4]!=b'\xfe\xff\xff\xff':
            raise ValueError('invalid response')
        key=(data[4:8],data[8]&15)
        index=data[8]>>4
        if (ident and key!=ident) or index>=key[1] or index in parts:
            raise ValueError('bad fragment')
        ident=key
        parts[index]=data[9:]
        if len(parts)==key[1]:
            return b''.join(parts[i] for i in range(len(parts))).removeprefix(HEADER)
    raise ValueError('incomplete packet')

def request(sock,query):
    sock.send(HEADER+query+(HEADER if query==b'V' else b''))
    data=receive(sock)
    if len(data)==5 and data[0]==65:
        sock.send(HEADER+query+data[1:])
        data=receive(sock)
    return data

def query(address):
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.settimeout(1.3)
        sock.connect(endpoint(address))
        start=time.monotonic()
        info=check_info(request(sock,INFO))
        ping=round(1000*(time.monotonic()-start))
        check_rules(request(sock,b'V'))
        return (*info,ping)

def steam_uri(address):
    ip,port=endpoint(address)
    return f'steam://connect/{ip}:{port}'

def main():
    import tkinter as tk
    from tkinter import ttk,messagebox
    path=Path(os.environ['LOCALAPPDATA'])/'GoldDeck'/'trusted.txt'
    path.parent.mkdir(parents=True,exist_ok=True)
    root=tk.Tk()
    root.title('GoldDeck   /   Counter-Strike 1.6   ·   Steam')
    root.minsize(800,390)
    root.geometry('890x460')
    root.configure(bg='#4c5844',padx=14,pady=14)
    style=ttk.Style()
    style.theme_use('clam')
    style.configure('.',background='#4c5844',foreground='#d8ded3',font=('Tahoma',10))
    style.configure('Treeview',background='#3e4637',fieldbackground='#3e4637',rowheight=25)
    style.map('Treeview',background=[('selected','#707e60')])
    style.map('TButton',background=[('active','#69765d')])
    style.configure('Treeview.Heading',background='#56634d',foreground='#e5eadf')
    ttk.Label(root,text='Интернет   /   Доверенные паблики',font=('Tahoma',13,'bold')).pack(anchor='w')
    ttk.Label(root,text='CS 1.6   ·   25 штатных карт   ·   Без пароля и ботов   ·   Скрытые плагины нельзя проверить через A2S.').pack(anchor='w',pady=(4,12))
    table=ttk.Treeview(root,columns=('name','map','players','ping','address'),show='headings',selectmode='browse')
    for col,title,w in zip(table['columns'],['Сервер','Карта','Игроки','Пинг','Адрес'],[300,110,75,60,165]):
        table.heading(col,text=title,anchor='w')
        table.column(col,width=w,stretch=col=='name')
    table.pack(fill='both',expand=True)
    status=tk.StringVar()
    ttk.Label(root,textvariable=status).pack(anchor='w',pady=8)
    controls=ttk.Frame(root)
    controls.pack(fill='x')
    pool=ThreadPoolExecutor(max_workers=4)
    trusted=[]
    pending={}
    if path.exists():
        for line in path.read_text('utf8').splitlines()[:64]:
            try:ip,port=endpoint(line)
            except ValueError:continue
            addr=f'{ip}:{port}'
            if addr not in trusted:trusted.append(addr)
    address=ttk.Combobox(controls,width=22,values=trusted,foreground='black')
    address.pack(side='left',padx=(0,5))
    def change(remove):
        if pending:return
        try:ip,port=endpoint(address.get())
        except ValueError:
            status.set('Введите публичный IPv4 и порт, например в формате IP:27015.')
            return
        addr=f'{ip}:{port}'
        if remove:
            if addr in trusted:trusted.remove(addr)
        elif addr not in trusted:
            if len(trusted)>=64:
                status.set('Список заполнен (64 адреса).')
                return
            trusted.append(addr)
        path.write_text(''.join(v+'\n' for v in trusted),'utf8')
        address.configure(values=trusted)
        address.set('')
        refresh()
    def refresh(join=None):
        if pending:return
        if join is None:table.delete(*table.get_children())
        for addr in ([join] if join else trusted):
            if addr in trusted:pending[addr]=pool.submit(query,addr)
        def display():
            for addr,future in list(pending.items()):
                if not future.done():continue
                del pending[addr]
                if table.exists(addr):table.delete(addr)
                try:name,level,count,limit,ping=future.result()
                except (OSError,ValueError):
                    if join:messagebox.showinfo('Steam','Сервер недоступен или больше не проходит проверку.')
                    continue
                table.insert('','end',iid=addr,values=(name,level,f'{count}/{limit}',ping,addr))
                if join:
                    if count>=limit:messagebox.showinfo('Steam','На сервере нет мест.')
                    else:
                        try:os.startfile(steam_uri(addr))
                        except OSError:messagebox.showerror('Steam','Не удалось открыть ссылку Steam.')
            if pending:
                status.set(f'Проверка серверов: осталось {len(pending)}…')
                root.after(100,display)
            else:
                status.set(f'Прошли фильтр: {len(table.get_children())} из {len(trusted)}.' if trusted else
                           'Добавьте IP:порт сервера, на котором вы подтвердили отсутствие модов.')
        display()
    def connect(event=None):
        if table.selection():refresh(table.selection()[0])
    table.bind('<Double-1>',connect)
    table.bind('<Return>',connect)
    table.bind('<<TreeviewSelect>>',lambda _:address.set(table.selection()[0]) if table.selection() else None)
    for label,action in [('Доверять адресу',lambda:change(False)),('Убрать',lambda:change(True)),
                         ('Обновить',refresh),('Подключиться в Steam',connect)]:
        ttk.Button(controls,text=label,command=action).pack(side='left',padx=3)
    refresh()
    root.mainloop()
    pool.shutdown(wait=False,cancel_futures=True)

if __name__=='__main__':main()
