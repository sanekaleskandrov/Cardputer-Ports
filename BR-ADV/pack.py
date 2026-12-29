"""Read the embedded, unencrypted Godot 4 PCK in the supplied Windows build."""
from pathlib import Path
from collections import Counter
import struct
import sys

default = Path(r'D:\Steam\steamapps\common\Buckshot Roulette\Buckshot Roulette_windows\Buckshot Roulette.exe')


class Pack:
    def __init__(self, path=default):
        self.path = Path(path)
        size = self.path.stat().st_size
        self.entries = {}
        with self.path.open('rb') as f:
            f.seek(-12, 2)
            length, magic = struct.unpack('<Q4s', f.read(12))
            if magic != b'GDPC' or length > size-12:
                raise ValueError('Missing PCK trailer')
            f.seek(size-12-length)
            magic, version, major, minor, patch, flags, base, count = struct.unpack('<4s5IQ64xI', f.read(100))
            if (magic, version, flags) != (b'GDPC', 2, 0):
                raise ValueError('Unsupported PCK')
            self.version = (major, minor, patch)
            for _ in range(count):
                n, = struct.unpack('<I', f.read(4))
                if n > 4096:
                    raise ValueError('Bad path')
                name = f.read(n).rstrip(b'\0').decode().removeprefix('res://')
                offset, n, flags = struct.unpack('<QQ16xI', f.read(36))
                if flags or base+offset+n > size-12:
                    raise ValueError(f'Unsupported entry: {name}')
                self.entries[name] = (base+offset, n)

    def read(self, name):
        offset, n = self.entries[name]
        with self.path.open('rb') as f:
            f.seek(offset)
            return f.read(n)

    def rounds(self):
        """Recover simple integer properties of RoundClass resources in main.scn."""
        scene = self.read(next(p for p in self.entries if p.endswith('-main.scn')))
        pos = scene.index(b'\x03\0\0\0..\0')
        names = []
        for _ in range(struct.unpack_from('<I', scene, pos-4)[0]):
            n, = struct.unpack_from('<I', scene, pos)
            names.append(scene[pos+4:pos+3+n].decode())
            pos += 4+n
        first = names.index('startingHealth')
        keys = ['startingHealth', 'amountLive', 'amountBlank', 'numberOfItemsToGrab']
        rows = []
        while (pos := scene.find(struct.pack('<II', first, 3), pos+1)) >= 0:
            values = {}
            for i in range(12):
                key, kind, value = struct.unpack_from('<III', scene, pos+i*12)
                if key != first+i or kind not in (2, 3):
                    break
                values[names[key]] = value
            if all(key in values for key in keys):
                rows.append([values[key] for key in keys])
        if len(rows) != 15 or any(not 1 <= a+b <= 8 or n > 8 or hp > 6 for hp,a,b,n in rows):
            raise ValueError('Unexpected campaign layout')
        return rows


if __name__ == '__main__':
    pack = Pack(*sys.argv[1:2])
    print('Godot', *pack.version, 'entries', len(pack.entries))
    for ext, count in Counter(Path(p).suffix for p in pack.entries).most_common():
        total = sum(size for p, (_, size) in pack.entries.items() if Path(p).suffix == ext)
        print(ext, count, total)
