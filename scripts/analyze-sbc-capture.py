#!/usr/bin/env python3
"""Decode local diagnostic SBC with FFmpeg; never plays audio or publishes logs."""
import argparse
import array
import json
import math
from pathlib import Path
import re
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('capture', type=Path)
parser.add_argument('--kind', choices=['offline', 'silence'], default='offline')
parser.add_argument('--output-dir', type=Path, default=Path('.local/sbc-analysis'))
args = parser.parse_args()
text = args.capture.read_text(errors='replace')
if args.kind == 'offline':
    frames = {}
    for index, size, payload in re.findall(r'OFFLINE_SBC index=(\d+) bytes=(\d+) hex=([0-9a-f]{210})', text):
        if int(size) == 105:
            frames[int(index)] = bytes.fromhex(payload)
    if sorted(frames) != list(range(128)):
        raise SystemExit(f'Incomplete capture: {len(frames)}/128 complete unique frames')
    encoded = b''.join(frames[i] for i in range(128))
else:
    match = re.search(r'SBC_SILENCE_HEX=([0-9a-f]{512})', text)
    if not match:
        raise SystemExit('No complete encoded silence snapshot')
    encoded = bytes.fromhex(match[1])[:210]
for offset in range(0, len(encoded), 105):
    if encoded[offset:offset + 3] != bytes.fromhex('9cbd2e'):
        raise SystemExit('Unexpected SBC framing or codec parameters')
args.output_dir.mkdir(parents=True, exist_ok=True)
sbc = args.output_dir / f'{args.kind}.sbc'
pcm = args.output_dir / f'{args.kind}.s16le'
sbc.write_bytes(encoded)
subprocess.run(['ffmpeg', '-v', 'error', '-f', 'sbc', '-i', str(sbc), '-f', 's16le',
                '-acodec', 'pcm_s16le', str(pcm), '-y'], check=True)
samples = array.array('h')
samples.frombytes(pcm.read_bytes())
left, right = samples[::2], samples[1::2]
report = {'sbc_frames': len(encoded) // 105, 'pcm_frames': len(left),
          'sample_rate': 44100, 'channels': 2, 'codec': 'SBC joint stereo',
          'peak': max(map(abs, samples)),
          'rms': math.sqrt(sum(x*x for x in samples) / len(samples)),
          'max_channel_difference': max(abs(a-b) for a,b in zip(left,right))}
if args.kind == 'offline':
    crossings = [i for i in range(1025, len(left)) if left[i-1] <= 0 < left[i]]
    frequency = (len(crossings)-1)*44100/(crossings[-1]-crossings[0])
    report['frequency_hz'] = frequency
    if not (435 < frequency < 445 and 100 < report['peak'] < 1000):
        raise SystemExit(f'Unexpected decoded nonzero self-test: {report}')
elif report['peak'] != 0:
    raise SystemExit('Silence snapshot did not decode to silence')
print(json.dumps(report, indent=2))
