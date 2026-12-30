"""Read the private test host's little-endian event counters. Counts are not shots."""
import argparse
import re
import struct
from pathlib import Path

def read(path):
    name = re.fullmatch(r'lab-(\d+)\.bin', path.name)
    data = struct.unpack('<32I', path.read_bytes())
    if not name or data[30:] != (0x3742414c, int(name[1])):
        raise ValueError(f'Bad LAB7 header or filename: {path}')
    return data

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace', type=Path)
    parser.add_argument('--before', type=Path, help='Earlier copy with same name and PID')
    args = parser.parse_args()
    data = read(args.trace)
    if args.before:
        old = read(args.before)
        if old[31] != data[31] or any(a < b for a,b in zip(data,old)):
            raise ValueError('Different PID, reversed samples or counter wrap')
        data = [a-b for a,b in zip(data,old)]
    print('Policy          no deny       deny')
    for i, label in enumerate('eligibility strength danger chain reservation idle flak notification'.split()):
        print(f'{label:14} {data[2*i]:8} {data[2*i+1]:10}')
    print('chain erase / extra parent / miss:', *data[16:19])
    if any(data[19:25]):
        for i,k in enumerate(('plan','state=1','other')):
            print(k, 'danger inactive/active:', *data[19+i*2:21+i*2])
    print('For ore compare snapshot_digest, read_digest and substitute in host.log.')
