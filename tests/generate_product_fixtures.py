"""Generate synthetic products through the actual pinned Forge authoring engine."""
from pathlib import Path
from dataclasses import replace
import sys,struct,zlib
from skellforge.factory_unified_product import Product
root=Path(sys.argv[1]);root.mkdir(exist_ok=True)
p=Product.from_description('spectral: reduce muddiness; signal: soft clip with drive 2','c198aa25-08cc-4ccc-b030-158d8b6e23a2')
for i,v in enumerate((.25,.75)):
    p.set(next(iter(p.values)),v);(root/f'profile{i}.bin').write_bytes(p.capsule())
q=Product.from_description('spectral: reduce muddiness; signal: soft clip with drive 2','d198aa25-08cc-4ccc-b030-158d8b6e23a2');(root/'foreign.bin').write_bytes(q.capsule())
# Same self-declared state fingerprint, different executable graph. A CRC is
# not an authorization proof. The slot must compare actual graph bytes.
q=Product([replace(s,wet=.5) for s in p.graph['stages']],p.product)
b=bytearray(q.capsule());b[16:48]=p.capsule()[16:48];b[-4:]=struct.pack('<I',zlib.crc32(b[:-4]));(root/'forged.bin').write_bytes(b)
