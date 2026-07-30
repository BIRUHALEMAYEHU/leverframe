#!/usr/bin/env python3
"""Normalize text files to LF; used before lock commit / patch export."""
from pathlib import Path

SKIP = {".git", "build"}
TEXT_EXT = {
    ".cc", ".hpp", ".h", ".c", ".txt", ".md", ".py", ".sh", ".yml", ".yaml",
    ".cmake", ".json", ".gitignore",
}


def main() -> None:
    root = Path(__file__).resolve().parents[1]
    for p in root.rglob("*"):
        if not p.is_file():
            continue
        if any(part in SKIP for part in p.parts):
            continue
        if p.suffix.lower() not in TEXT_EXT and p.name not in {
            "CMakeLists.txt",
            "LICENSE",
            "README.md",
            "build.sh",
            "project.yaml",
        }:
            continue
        data = p.read_bytes()
        if b"\0" in data:
            continue
        fixed = data.replace(b"\r\n", b"\n").replace(b"\r", b"\n")
        if fixed != data:
            p.write_bytes(fixed)
            print("lf", p.relative_to(root))


if __name__ == "__main__":
    main()
