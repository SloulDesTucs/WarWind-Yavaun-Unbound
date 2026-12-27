"""Package tracked project files and the executables built by this checkout."""
from hashlib import sha256
from pathlib import Path
import subprocess
from zipfile import ZipFile, ZIP_DEFLATED

outputs = [
    "WarWind-Yavaun-Unbound.exe",
    "Source/Replay-Lab.exe",
    "Source/Optional-ModernGraphics/Files/dsound.dll",
    "War Wind - Map generator/WarWind-Map-Generator.exe",
]
tracked = subprocess.check_output(["git", "ls-files", "-z"]).decode().split("\0")
package = Path("dist/WarWind-Yavaun-Unbound.zip")
package.parent.mkdir(exist_ok=True)
with ZipFile(package, "w", ZIP_DEFLATED) as archive:
    for name in sorted(set(outputs + [n for n in tracked if n and not n.startswith(".")])):
        archive.write(name, name)
with ZipFile(package) as archive:
    assert archive.testzip() is None
    for name in outputs:
        assert archive.read(name)[:2] == b"MZ", name
digest = sha256(package.read_bytes()).hexdigest()
(package.parent / "SHA256SUMS.txt").write_text(f"{digest}  {package.name}\n", encoding="ascii")
