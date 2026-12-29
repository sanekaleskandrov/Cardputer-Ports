"""Convert the supplied local WAV files for streaming from the card."""
from pathlib import Path
import os
import wave
import numpy as np
from scipy.signal import resample_poly
from pack import default

folder = Path(os.environ.get("BR_EXE",default)).parent / "Original Soundtrack"
dest = Path(__file__).parent / "BinDeck/Games/BR"
dest.mkdir(parents=True,exist_ok=True)
tracks = ["Before Every Load", "General Release", "Blank Shell", "Socket Calibration",
          "70K", "You are an Angel", "Monochrome LCD"]
for i, title in enumerate(tracks):
    source = next(folder.rglob(title+'.wav'),None)
    if source is None:
        print('Missing optional track:',title)
        continue
    with wave.open(str(source)) as f:
        if f.getsampwidth()!=2 or f.getframerate()!=44100:
            raise ValueError(f'Unsupported WAV: {source}')
        raw = np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,f.getnchannels())
        mono = resample_poly(raw.mean(axis=1,dtype=np.float32),160,441)
    pcm = np.clip(np.rint(mono / 256),-127,127).astype(np.int8)
    pcm = np.pad(pcm,(0,-len(pcm)%1024))
    (dest/f'M{i}.PCM').write_bytes(pcm.tobytes())
    print(title,len(pcm))
