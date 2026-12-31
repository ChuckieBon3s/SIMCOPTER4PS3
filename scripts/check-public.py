"""Check indexed paths before publishing. Manual content review is still required."""
from pathlib import PurePosixPath
import subprocess
import sys

blocked = set("iso zip rar 7z pkg exe bin elf self sfo dll dat smk sc2 wav scv key pem pyc".split())
paths = subprocess.check_output(["git", "ls-files", "-z"]).decode().split("\0")
errors = []
for name in filter(None, paths):
    p = PurePosixPath(name.casefold())
    if (p.suffix[1:] in blocked or "sc_data" in p.parts
            or p.name.startswith(".env") or p.parts[0] in {"game", "parts", "lift", "build"}
            or p.parts[0].startswith("build-") or p.parts[0].endswith("-check")):
        errors.append(name)
if errors:
    sys.exit("Remove private files from the Git index before publishing:\n" + "\n".join(errors))
print("Tracked paths passed the public source check.")
