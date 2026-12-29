"""Static inspection only: APK manifest, level records, ELF gameplay symbols/constants."""
import base64
import collections
import gzip
import hashlib
import io
from pathlib import Path
import re
import struct
import sys
import zipfile

import capstone
from elftools.elf.elffile import ELFFile


def pairs(row):
    a = row.split(',')
    return dict(zip(a[::2], a[1::2]))


def level(apk, number):
    packed = apk.read(f'assets/levels/{number}.txt').strip()
    text = gzip.decompress(base64.urlsafe_b64decode(packed + b'===')).decode()
    head, *objects = text.rstrip(';\0').split(';')
    return pairs(head), [pairs(o) for o in objects if o]


def classic_frames(elf):
    """Read the first registrations of ObjectToolbox in the supplied arm64 build."""
    data = elf.stream.getbuffer()
    cs = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
    init = elf.get_section_by_name('.dynsym').get_symbol_by_name('_ZN13ObjectToolbox4initEv')[0]
    addr = init.entry.st_value + init.entry.st_size - 4
    pos = next(elf.address_offsets(addr))
    _, _, op, target = next(cs.disasm_lite(bytes(data[pos:pos+4]), addr))
    assert op == 'b'
    addr = int(target[1:], 0)
    pos = next(elf.address_offsets(addr))
    regs, frames, key = {}, {}, 1
    for pc, _, op, text in cs.disasm_lite(bytes(data[pos:pos+9500]), addr):
        a = text.split(', ')
        if op == 'adrp':
            regs[a[0]] = int(a[1][1:], 0)
        if op == 'add' and a[1] in regs and a[2].startswith('#'):
            regs[a[0]] = regs[a[1]] + int(a[2][1:], 0)
        if op == 'mov' and a[0].startswith('w') and a[1].startswith('#'):
            key = int(a[1][1:], 0)
        if op == 'mov' and a[1] in regs:
            regs[a[0]] = regs[a[1]]
        if op == 'bl' and text == '#0x688b58':
            off = next(elf.address_offsets(regs['x1']))
            name = bytes(data[off:off+80]).split(b'\0')[0].decode('ascii')
            if name.endswith('.png'):
                frames[key] = name
            if key == 142:
                break
    assert frames[1] == 'square_01_001.png' and frames[142] == 'secretCoin_01_001.png'
    return frames


def normal_motion(elf):
    """Loads into yStart, gravity and horizontal velocity for the 0.9 branch."""
    sym = elf.get_section_by_name('.dynsym').get_symbol_by_name('_ZN12PlayerObject13updateTimeModEfb')[0]
    cs = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
    addr = sym.entry.st_value + 0x40
    pos = next(elf.address_offsets(addr))
    raw = elf.stream.getbuffer()
    values = []
    for _, _, op, args in cs.disasm_lite(bytes(raw[pos:pos+24]), addr):
        if op == 'ldr' and args.startswith('x0, #'):
            offset = next(elf.address_offsets(int(args[5:], 0)))
            values.append(struct.unpack_from('<d', raw, offset)[0])
    assert len(values) == 3 and 11 < values[0] < 12 and 0.9 < values[1] < 1 and 5 < values[2] < 6
    return values


def literals(elf, func, trace=False):
    raw = elf.stream.getbuffer()
    start = func.entry.st_value
    offset = next(elf.address_offsets(start))
    dis = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
    pages = {}
    found = set()
    for pc, _, op, args in dis.disasm_lite(bytes(raw[offset:offset+func.entry.st_size]), start):
        comment = ''
        if op == 'adrp':
            dest, page = args.split(', #')
            pages[dest] = int(page, 0)
        if op == 'ldr':
            arg = re.fullmatch(r'([sd])\d+, \[(x\d+)(?:, #(\w+))?\]', args)
            rel = re.fullmatch(r'([sd])\d+, #(0x\w+)', args)
            if rel or (arg and arg[2] in pages):
                address = int(rel[2], 0) if rel else pages[arg[2]] + int(arg[3] or '0', 0)
                pos = next(elf.address_offsets(address), None)
                if pos is not None:
                    value, = struct.unpack_from('<f' if args[0] == 's' else '<d', raw, pos)
                    if 0.0001 < abs(value) < 10000:
                        comment = f' = {value:.9g}'
                        found.add(round(value, 7))
        if op == 'fmov' and '#' in args:
            found.add(float(args.split('#')[-1]))
        for copy in re.findall(r'^(x\d+),', args):
            if op in ('ldr', 'ldp', 'mov', 'add', 'sub'):
                pages.pop(copy, None)
        if trace:
            print(f'+{pc-start:04x} {op} {args}{comment}')
    return sorted(found)


def main(path, *filters):
    print('SHA256', hashlib.sha256(Path(path).read_bytes()).hexdigest())
    with zipfile.ZipFile(path) as apk:
        manifest = apk.read('AndroidManifest.xml').decode('utf-16le', 'ignore')
        print('Manifest:', re.findall(r'(?:com\.robtopx\.\w+|\d+\.\d+\.\d+)', manifest)[:2])
        for item in apk.infolist():
            if item.filename.startswith('lib/'):
                print(item.filename, item.file_size)
        raw = apk.read('lib/arm64-v8a/libcocos2dcpp.so')
        elf = ELFFile(io.BytesIO(raw))
        table = elf.get_section_by_name('.dynsym')
        print(elf.header.e_machine, 'symbols:', table.num_symbols())
        if not filters:
            print('Normal speed: yStart, gravity, base dx:', normal_motion(elf))
            print('ObjectToolbox: frames identified:', len(classic_frames(elf)))
            for idx in list(range(1, 23)) + [3001, 5001, 5002, 5003, 5004]:
                header, objects = level(apk, idx)
                counts = collections.Counter(o['1'] for o in objects)
                print(f'{idx:4d}: {len(objects):5d} objects, {len(counts):3d} ids, '
                      f'max x={max(float(o["2"]) for o in objects):8.1f}')
        for sym in table.iter_symbols():
            if not sym.name.startswith('_ZN12PlayerObject') or not sym.entry.st_size:
                continue
            if not any(x in sym.name for x in filters or
                       ['4initE', 'updateJumpE', 'getCurrentXVelocity', 'updateMoveE',
                        'bumpPlayer', 'ringJumpE', '6updateEf', 'resetStateVariables']):
                continue
            print(sym.name, hex(sym.entry.st_value), sym.entry.st_size,
                  literals(elf, sym, bool(filters)))


if __name__ == '__main__':
    main(*sys.argv[1:])
