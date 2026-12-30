"""Check the application envelope and board profile before publishing."""
import hashlib
import struct
import sys
from pathlib import Path

image = Path(sys.argv[1]).read_bytes()
if not (56 <= len(image) <= 2880 * 1024 and image[0] == 0xE9 and
        image[12:14] == b"\x0c\x00" and image[23] == 1 and 1 <= image[1] <= 16):
    sys.exit("Unexpected ESP32-C2 application header or size")
if hashlib.sha256(image[:-32]).digest() != image[-32:]:
    sys.exit("Invalid application digest")
offset = 24
checksum = 0xEF
for _ in range(image[1]):
    length = struct.unpack_from("<I", image, offset + 4)[0]
    offset += 8
    for byte in image[offset:offset + length]:
        checksum ^= byte
    offset += length
if (offset | 15) != len(image) - 33 or image[-33] != checksum:
    sys.exit("Invalid segment lengths or checksum")
if not all(marker in image for marker in (b"C2Probe|", b"FastRead", b"ReturnState")):
    sys.exit("Missing HY-ZGCZ008 profile")
if b"c2trial" not in image or b"c2return" not in image:
    sys.exit("Missing trial confirmation or Safeboot timer")
if b"/home/" in image:
    sys.exit("Unexpected local build path")
print(hashlib.sha256(image).hexdigest(), Path(sys.argv[1]).name)
