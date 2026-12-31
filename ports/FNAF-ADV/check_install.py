"""Use the packaged ZIP with a temporary FAT-style directory tree."""
from pathlib import Path
import os
from tempfile import TemporaryDirectory
from zipfile import ZipFile
import install

def verify():
    root=install.root
    with TemporaryDirectory(dir=Path(os.environ['TEMP'])/'opencode') as path:
        temp=Path(path)
        with ZipFile(root/'FNAF-ADV-setup.zip') as kit:kit.extractall(temp)
        for name in ['README.md','install.py','SHA256.txt','FNAF-Cardputer-ADV.zip']:
            assert install.digest(root/name)==install.digest(temp/name)
        install.card=temp/'CARD'
        install.identify=lambda:None
        card=install.card
        original={'Games/PVZ/LAWN.SAV':b'existing progress','Firmware/BinDeck.bin':b'loader',
                  'Games/FNAF/MOD.DAT':b'user mod'}
        for name,data in original.items():
            file=card/name;file.parent.mkdir(exist_ok=True,parents=True);file.write_bytes(data)
        hashes={p:h for h,p in (s.split() for s in (temp/'SHA256.txt').read_text().splitlines())}
        with ZipFile(temp/'FNAF-Cardputer-ADV.zip') as z:
            install.install(z,hashes)
            save=card/install.save
            data=bytearray(save.read_bytes());data[530:534]=b'PLAY';save.write_bytes(data)
            install.install(z,hashes)
            assert save.read_bytes()==data
            game=card/install.game
            game.write_bytes(b'changed')
            try:install.install(z,hashes)
            except SystemExit as exc:assert 'Existing different file' in str(exc)
            else:raise AssertionError('Modified binary accepted')
            assert game.read_bytes()==b'changed' and not list(card.rglob('*.NEW'))
            for name,data in original.items():assert (card/name).read_bytes()==data
    print('Installation, repeat, modified binary refusal and unrelated files verified')
if __name__=='__main__':verify()
