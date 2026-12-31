"""Exercise installation and upgrade on temporary directories, without a device."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile
from hashlib import sha256
import os
import install

def verify():
    root=install.root
    temp=Path(os.environ['TEMP'])/'opencode'
    with TemporaryDirectory(dir=temp) as path,ZipFile(root/'PVZ-Cardputer-ADV.zip') as archive:
        install.root=Path(path)
        install.card=install.root/'card'
        install.identify=lambda:None
        hashes={p:h for h,p in (s.split() for s in (root/'SHA256.txt').read_text().splitlines())}
        card=install.card
        card.mkdir()
        other=card/'Firmware/BinDeck.bin'
        other.parent.mkdir()
        other.write_bytes(b'other firmware')
        mod=card/'Games/PVZ/MOD.DAT'
        mod.parent.mkdir(parents=True)
        mod.write_bytes(b'user data')
        install.install(archive,hashes)
        game=card/install.game
        game.write_bytes(b'customized binary')
        try:install.install(archive,hashes)
        except SystemExit as exc:assert 'Existing different file' in str(exc)
        else:raise AssertionError('Modified binary accepted')
        assert game.read_bytes()==b'customized binary'
        old=temp/'pvz/v1/PVZ-Cardputer-ADV.zip'
        if old.exists():
            with ZipFile(old) as previous:
                for name,expected in install.legacy.items():
                    payload=previous.read(name)
                    assert sha256(payload).hexdigest()==expected
                    (card/name).write_bytes(payload)
            saved=bytearray(archive.read(install.save))
            saved[700:704]=b'PLAY'
            (card/install.save).write_bytes(saved)
            install.install(archive,hashes)
            for name,expected in install.legacy.items():
                assert install.digest(install.root/'backup-v1'/name)==expected
            assert (install.root/'backup-v1'/install.save).read_bytes()==saved
            assert (card/install.save).read_bytes()==saved
            assert not list(card.rglob('*.NEW'))
            print('v1 upgrade and backup verified')
        assert mod.read_bytes()==b'user data' and other.read_bytes()==b'other firmware'
        print('Fresh install, custom binary refusal and unrelated files verified')

if __name__=='__main__':verify()
