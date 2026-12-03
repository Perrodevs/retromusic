"""Remove absolute compiler paths in prebuilt newlib diagnostic strings without moving symbols."""
from pathlib import Path
import re
import sys
binary = Path(sys.argv[1])
data = binary.read_bytes()
# Keep filename suffixes (the linker can merge string tails) and all relocation offsets.
pattern = rb"/(?:home|Users)/[A-Za-z0-9_.+/-]+/newlib/libc/stdlib/(?=[A-Za-z0-9_-]+\.c\x00)"
data = re.sub(pattern, lambda match: b" " * len(match.group()), data)
binary.write_bytes(data)
