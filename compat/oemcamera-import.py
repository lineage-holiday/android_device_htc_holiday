#!/usr/bin/env python3
"""Fix a front camera crash in HTC's sensor library in the build output."""
import hashlib
from pathlib import Path
import sys

data = bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(data).hexdigest() != 'da3959616eae7d7be26bd127c1775a129845d82c931d0f987c24b6a211d829bf':
    raise SystemExit('Unknown liboemcamera ABI. Check the pinned Holiday vendor revision.')
# vfe_process_VFE_ID_SOF_ACK updates the sharpness filter before it checks for
# a YUV sensor. The front sensor is one and has no tuning table, so that call
# reads a null pointer. Do the same steps with the check first.
start = 0x41ef6
old = bytes.fromhex('2846'          # mov    r0, r5
                    '08f026f8'      # bl     vfe_util_sharpness_afilter
                    '0021'          # movs   r1, #0
                    '84f86411'      # strb.w r1, [r4, #356]
                    'd5f84004'      # ldr.w  r0, [r5, #1088]  (1 = YUV)
                    '50b9')         # cbnz   r0, 41f1e
new = bytes.fromhex('0021'          # movs   r1, #0
                    '84f86411'      # strb.w r1, [r4, #356]
                    'd5f84004'      # ldr.w  r0, [r5, #1088]
                    '68b9'          # cbnz   r0, 41f1e
                    '2846'          # mov    r0, r5
                    '08f020f8')     # bl     vfe_util_sharpness_afilter
if len(old) != len(new) or data[start:start + len(old)] != old:
    raise SystemExit('Unexpected HTC frame start code')
data[start:start + len(new)] = new
Path(sys.argv[2]).write_bytes(data)
