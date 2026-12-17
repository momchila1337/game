"""Embed the exact Lua source so the binary does not depend on cwd."""
from pathlib import Path
import sys

data = Path(sys.argv[1]).read_bytes()
with Path(sys.argv[2]).open("w", encoding="ascii") as out:
    out.write("static const unsigned char script[] = {\n")
    for i in range(0, len(data), 24):
        out.write(",".join(map(str, data[i:i+24])) + ",\n")
    out.write("};\n")
