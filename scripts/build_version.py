Import("env")

from pathlib import Path
import re


project_dir = Path(env.subst("$PROJECT_DIR"))
version = (project_dir / "VERSION").read_text(encoding="utf-8").strip()
if not re.fullmatch(r"(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)", version):
    raise ValueError("VERSION deve conter um SemVer MAJOR.MINOR.PATCH válido")

env.Append(CPPDEFINES=[
    ("MADBIT_FIRMWARE_VERSION", env.StringifyMacro(version))
])
