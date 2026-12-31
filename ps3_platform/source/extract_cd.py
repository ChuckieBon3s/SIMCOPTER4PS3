"""Read an ISO 9660 disc or one ISO inside a ZIP. Never launch guest code."""
import hashlib
from pathlib import Path
import shutil
import struct
import sys
import tempfile
import zipfile

BLOCK = 2048
CLASSICS = "a20bc20616f705df9d2a700c397704e93aea087c1167d54137fa4efaddf392b4"
GAME = Path("full/pkg/USRDIR/game/SIMCOPTER")
EXE = Path("lift/game/SIMCOPTER/SimCopter.exe")


def extent(record):
    return (struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0])


def extract(stream, external):
    size = stream.seek(0, 2)

    def read(block, count):
        if block * BLOCK + count > size:
            raise ValueError("Extent exceeds ISO size")
        stream.seek(block * BLOCK)
        data = stream.read(count)
        if len(data) != count:
            raise ValueError("Short ISO read")
        return data

    def directory(block, count):
        if count > 16 * 1024**2:
            raise ValueError("Invalid directory length")
        data = read(block, count)
        pos = 0
        while pos < count:
            length = data[pos]
            if not length:
                pos = (pos // BLOCK + 1) * BLOCK
                continue
            record = data[pos:pos+length]
            pos += length
            if len(record) < 34 or 33 + record[32] > len(record):
                raise ValueError("Bad ISO directory entry")
            raw = record[33:33+record[32]]
            if raw in (b"\0", b"\1"):
                continue
            name = raw.decode("ascii").split(";")[0].rstrip(".")
            if not name or "/" in name or "\\" in name or "\0" in name:
                raise ValueError(f"Invalid disc path {name!r}")
            yield name, extent(record), bool(record[25] & 2)

    pvd = read(16, BLOCK)
    if pvd[:7] != b"\x01CD001\x01":
        raise ValueError("Expected a 2048-byte-sector ISO 9660 disc")
    root = next((e for name, e, folder in directory(*extent(pvd[156:190]))
                 if name == "SIMCOPTER" and folder), None)
    if root is None:
        raise ValueError("Missing /SIMCOPTER directory")
    data = next((read(*e) for name, e, folder in directory(*root)
                 if not folder and name.upper() == "SIMCOPTER.EXE" and e[1] == 1569280), b"")
    if hashlib.sha256(data).hexdigest() == CLASSICS:
        print("Matched Classics executable on disc")
    else:
        data = external.read_bytes() if external.is_file() else b""
        if hashlib.sha256(data).hexdigest() != CLASSICS:
            raise SystemExit(f"Disc EXE is missing or different. Supply Classics 1.0.1.4 as argument 2, SHA256 {CLASSICS}")
        print("Using verified external Classics executable", external)
    EXE.write_bytes(data)
    seen = set()

    def walk(location, dst):
        if location in seen or len(dst.parts) > 32:
            raise ValueError("Repeated or excessively deep ISO directory")
        seen.add(location)
        dst.mkdir(parents=True)
        for name, entry, folder in directory(*location):
            path = dst / name
            if folder:
                walk(entry, path)
            elif path.suffix.lower() not in {".exe", ".dll"}:
                block, remaining = entry
                with path.open("xb") as output:
                    while remaining:
                        length = min(remaining, 1024**2)
                        output.write(read(block, length))
                        block += length // BLOCK
                        remaining -= length

    walk(root, GAME)


if __name__ == "__main__":
    disc, external = map(Path, sys.argv[1:])
    if disc.suffix.lower() == ".zip":
        with zipfile.ZipFile(disc) as archive, tempfile.TemporaryFile() as iso:
            names = [n for n in archive.namelist() if n.lower().endswith(".iso")]
            if len(names) != 1:
                sys.exit("Expected exactly one ISO in ZIP")
            with archive.open(names[0]) as source:
                shutil.copyfileobj(source, iso)
            extract(iso, external)
    else:
        with disc.open("rb") as iso:
            extract(iso, external)
