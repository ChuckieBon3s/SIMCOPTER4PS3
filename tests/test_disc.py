"""Exercise the ISO reader with synthetic data and no game files."""
import hashlib
from io import BytesIO
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from ps3_platform.source import extract_cd as cd


def record(name, block, size, folder=False):
    entry = bytearray(33 + len(name))
    entry[0] = len(entry)
    struct.pack_into("<I", entry, 2, block)
    struct.pack_into("<I", entry, 10, size)
    entry[25] = 2 if folder else 0
    entry[32] = len(name)
    entry[33:] = name
    return entry


def fixture(name=b"CITY.BMP;1"):
    image = BytesIO()
    image.seek(16 * cd.BLOCK)
    image.write(b"\x01CD001\x01")
    image.seek(16 * cd.BLOCK + 156)
    image.write(record(b"\0", 18, 2048, True))
    image.seek(18 * cd.BLOCK)
    image.write(record(b"SIMCOPTER", 19, 2048, True))
    image.seek(19 * cd.BLOCK)
    image.write(record(b"SIMCOPTER.EXE;1", 21, 1569280))
    image.write(record(b"OLD.DLL;1", 20, 4))
    image.write(record(name, 20, 4))
    image.seek(20 * cd.BLOCK)
    image.write(b"test")
    image.seek(21 * cd.BLOCK)
    image.write(b"A" * 1569280)
    return image


class DiscTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.base = Path(tmp.name)
        self.exe = self.base / "selected.exe"
        self.external = self.base / "external.exe"
        self.game = self.base / "game"
        paths = patch.multiple(cd, GAME=self.game, EXE=self.exe)
        paths.start()
        self.addCleanup(paths.stop)

    def test_disc_first(self):
        digest = hashlib.sha256(b"A" * 1569280).hexdigest()
        with patch.object(cd, "CLASSICS", digest):
            cd.extract(fixture(), self.external)
        self.assertEqual(self.exe.stat().st_size, 1569280)
        self.assertEqual(list(self.game.iterdir()), [self.game / "CITY.BMP"])
        self.assertEqual((self.game / "CITY.BMP").read_bytes(), b"test")

    def test_external(self):
        self.external.write_bytes(b"alternate test input")
        with patch.object(cd, "CLASSICS", hashlib.sha256(self.external.read_bytes()).hexdigest()):
            cd.extract(fixture(), self.external)
        self.assertEqual(self.exe.read_bytes(), self.external.read_bytes())

    def test_wrong_version(self):
        with self.assertRaises(SystemExit):
            cd.extract(fixture(), self.external)
        self.assertFalse(self.exe.exists())

    def test_bad_name(self):
        with patch.object(cd, "CLASSICS", hashlib.sha256(b"A" * 1569280).hexdigest()):
            with self.assertRaises(ValueError):
                cd.extract(fixture(b"../outside"), self.external)
        self.assertFalse((self.base / "outside").exists())

    def test_truncated(self):
        with self.assertRaises(ValueError):
            cd.extract(BytesIO(b"short"), self.external)
