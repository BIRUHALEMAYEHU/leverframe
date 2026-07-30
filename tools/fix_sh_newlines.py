#!/usr/bin/env python3
from pathlib import Path

for p in Path("tools").glob("*.sh"):
    data = p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n")
    p.write_bytes(data)
    print("fixed", p)
