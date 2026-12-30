#!/usr/bin/env python3
"""Copy ARM64 ELF libraries from explicitly supplied, authorized local APKs.

No networking, APK acquisition, decompilation, or license verification.
Outputs are private, git-ignored, and never overwritten.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import tempfile
import zipfile

PREFIX = "lib/arm64-v8a/"
NAME = re.compile(r"lib[A-Za-z0-9_.+-]+\.so")
MAX_FILE = 2 * 1024**3
MAX_TOTAL = 8 * 1024**3

def arm64_shared(header):
    return (
        len(header) >= 64
        and header[:4] == b"\x7fELF"
        and header[4:7] == b"\x02\x01\x01"
        and struct.unpack_from("<HH", header, 16) == (3, 183)
    )

def extract(apks, kind):
    root = Path(__file__).resolve().parent.parent
    private = root / ".local"
    parent = private / "extracted"
    for directory in (private, parent):
        if directory.is_symlink():
            raise ValueError("Local output directory must not be a symlink")
        directory.mkdir(exist_ok=True)
    target = parent / kind
    if target.exists() or target.is_symlink():
        raise ValueError(f"Output exists: {target}. Move it privately before repeating.")
    stage = Path(tempfile.mkdtemp(prefix=f".{kind}-", dir=parent))
    try:
        libs = stage / "arm64-v8a"
        libs.mkdir()
        records = {}
        total = 0
        for apk in apks:
            apk = Path(apk)
            if not apk.is_file() or apk.suffix.lower() != ".apk":
                raise ValueError(f"Expected a local .apk file: {apk}")
            with zipfile.ZipFile(apk) as archive:
                for item in archive.infolist():
                    name = item.filename
                    if not name.startswith(PREFIX):
                        continue
                    base = name[len(PREFIX):]
                    if not NAME.fullmatch(base) or item.is_dir():
                        continue
                    if item.flag_bits & 1:
                        raise ValueError("Encrypted ZIP entry is not supported")
                    if not (64 <= item.file_size <= MAX_FILE):
                        raise ValueError(f"Unexpected library size: {base}")
                    total += item.file_size
                    if total > MAX_TOTAL:
                        raise ValueError("Total input library size exceeds safety limit")
                    fd, temporary_name = tempfile.mkstemp(dir=stage)
                    temporary = Path(temporary_name)
                    try:
                        with os.fdopen(fd, "wb") as out, archive.open(item) as src:
                            head = src.read(64)
                            if not arm64_shared(head):
                                raise ValueError(f"Not an ARM64 ELF shared object: {base}")
                            digest = hashlib.sha256(head)
                            out.write(head)
                            size = len(head)
                            while True:
                                chunk = src.read(1024 * 1024)
                                if not chunk:
                                    break
                                size += len(chunk)
                                if size > item.file_size:
                                    raise ValueError(f"Invalid expanded size: {base}")
                                digest.update(chunk)
                                out.write(chunk)
                        if size != item.file_size:
                            raise ValueError(f"Invalid expanded size: {base}")
                        sha = digest.hexdigest()
                        if base in records:
                            if records[base]["sha256"] != sha:
                                raise ValueError(f"Conflicting copies across APKs: {base}")
                            records[base]["apk_names"].append(apk.name)
                        else:
                            temporary.rename(libs / base)
                            records[base] = {
                                "name": base, "size": size, "sha256": sha,
                                "apk_names": [apk.name],
                            }
                    finally:
                        temporary.unlink(missing_ok=True)
        if not records:
            raise ValueError("No ARM64 ELF libraries found; check the APK splits")
        if kind == "minecraft" and "libminecraftpe.so" not in records:
            raise ValueError("libminecraftpe.so missing; supply the legitimate ARM64 split")
        (stage / "inventory.json").write_text(
            json.dumps({"kind": kind, "architecture": "arm64-v8a",
                        "libraries": sorted(records.values(), key=lambda r: r["name"])},
                       indent=2) + "\n",
            encoding="utf-8",
        )
        stage.rename(target)
        print(f"Extracted {len(records)} unique ARM64 libraries to {target}")
    finally:
        if stage.exists():
            shutil.rmtree(stage)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--kind", required=True, choices=["minecraft", "launcher"])
    parser.add_argument("apks", nargs="+", help="Local, legitimately acquired APK files")
    args = parser.parse_args()
    try:
        extract(args.apks, args.kind)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile) as error:
        parser.exit(1, f"Extraction failed: {error}\n")

if __name__ == "__main__":
    main()
