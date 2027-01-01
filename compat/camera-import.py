#!/usr/bin/env python3
"""Patch HTC's face library in the build output, keeping the vendor tree intact."""
import hashlib
from pathlib import Path
import sys

data = Path(sys.argv[1]).read_bytes()
if hashlib.sha256(data).hexdigest() != '8728adef2a8d19904cb912f58c7d2a5ff4265ba305b341ba85ac59cbdfdb1b0d':
    raise SystemExit('Unknown libcameraface ABI. Check the pinned Holiday vendor revision.')
# The original name also exists in libgui but expects a Nougat this pointer.
# The replacement has identical length and SysV ELF hash bucket (131 buckets).
old = b'_ZN7android13SensorManager16getDefaultSensorEi\0'
new = b'holiday_camera_default_sensor_for_legacy_00008\0'
if len(old) != len(new) or data.count(old) != 1:
    raise SystemExit('Unexpected HTC sensor import')
data = bytearray(data.replace(old, new))
# Make CameraFace::startFaceDetection return at once ("bx lr"). Its sensor
# listener blocks or crashes the camera service on Nougat, and the face engine
# crashed in malloc within seconds even without the listener.
start = 0x31ec
if data[start:start + 4] != bytes.fromhex('37b5124b'):
    raise SystemExit('Unexpected HTC face detection code')
data[start:start + 2] = bytes.fromhex('7047')
Path(sys.argv[2]).write_bytes(data)
