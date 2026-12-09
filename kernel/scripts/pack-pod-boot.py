#!/usr/bin/env python3
"""Pack a Pod boot or recovery image matching stock v0 header (page 4096, appended DTB),
and sign it with the public AOSP test verity key and stock footer certificate.

Adapted from erikb-lab/solstice-pod-gen3-androidtv (experimental/scripts/pack-pod-boot.py).
usage (python3 -I): pack-pod-boot.py <Image.gz> <dtb> <stock_boot.img> <ramdisk.gz> <out_unsigned.img> <out_signed.img>
Host-side only. Nothing here talks to the Pod.
"""
import hashlib
import os
import struct
import sys

from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding

KEY = os.environ["VERITY_KEY"]  # AOSP public test verity key (verity.pk8)

imgz, dtb, stock_p, rd_p, out_u, out_s = sys.argv[1:7]
with open(stock_p, "rb") as f:
    stock = f.read()
assert stock[:8] == b"ANDROID!"
ksz, kaddr, rsz, raddr, ssz, saddr, taddr, psz, dtsz, osver = struct.unpack_from("<10I", stock, 8)
name = stock[48:64]
cmdline = stock[64:576]
extra = stock[608:1632]
xc = os.environ.get("POD_EXTRA_CMDLINE", "").encode()
if xc:
    extra = (xc + b"\0").ljust(1024, b"\0")
assert psz == 4096 and dtsz == 0 and ssz == 0

with open(imgz, "rb") as f:
    img_bytes = f.read()
with open(dtb, "rb") as f:
    dtb_bytes = f.read()
kernel = img_bytes + dtb_bytes  # Image.gz-dtb layout
with open(rd_p, "rb") as f:
    ramdisk = f.read()

pad = lambda b: b + b"\0" * (-len(b) % psz)

sha = hashlib.sha1()
sha.update(kernel)
sha.update(struct.pack("<I", len(kernel)))
sha.update(ramdisk)
sha.update(struct.pack("<I", len(ramdisk)))
sha.update(struct.pack("<I", 0))
sha.update(struct.pack("<I", 0))
idf = sha.digest().ljust(32, b"\0")

hdr = (
    b"ANDROID!"
    + struct.pack("<10I", len(kernel), kaddr, len(ramdisk), raddr, 0, saddr, taddr, psz, 0, osver)
    + name
    + cmdline
    + idf
    + extra
)
body = pad(hdr) + pad(kernel) + pad(ramdisk)
with open(out_u, "wb") as f:
    f.write(body)
print("unsigned %s: %d bytes (kernel %d, ramdisk %d)" % (out_u, len(body), len(kernel), len(ramdisk)))

# Sign with footer certificate taken from the Pod's own stock boot image
foot_off = 4096 + len(pad(stock[4096:4096 + ksz])) + len(pad(stock[4096 + len(pad(stock[4096:4096 + ksz])):][:rsz]))
cert = stock[foot_off:foot_off + 1045]
assert cert[:2] == b"\x30\x82", "stock footer cert not found at 0x%x" % foot_off
with open(KEY, "rb") as f:
    key = serialization.load_pem_private_key(f.read(), password=None)
S = (len(body) + 4095) // 4096 * 4096
aa_body = b"\x13\x05/boot" + b"\x02\x04" + struct.pack(">I", S)
aa = b"\x30" + bytes([len(aa_body)]) + aa_body
padded = body + b"\0" * (S - len(body))
sig = key.sign(padded + aa, padding.PKCS1v15(), hashes.SHA256())
signed = padded + cert + aa + b"\x04\x82\x01\x00" + sig
with open(out_s, "wb") as f:
    f.write(signed)
print("signed   %s: %d bytes (padded %d + %d footer)" % (out_s, len(signed), S, len(signed) - S))
