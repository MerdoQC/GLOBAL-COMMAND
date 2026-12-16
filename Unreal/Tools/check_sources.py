"""Static preflight checks; not a replacement for Unreal compilation."""
from pathlib import Path
import ast
import json
import re
import sys

root = Path(__file__).resolve().parents[1]
project = root / "GlobalCommand"
source = project / "Source" / "GlobalCommand"
errors = []
checked = 0

def check(condition, message):
    global checked
    checked += 1
    if not condition:
        errors.append(message)

for name in ("GArcadeFlight", "GArcadeSea", "GArcadeGround", "GCommandController", "GDisplayHangar", "GAirCombat", "GCombat", "GBattle"):
    header, impl = source / (name + ".h"), source / (name + ".cpp")
    check(header.is_file() and impl.is_file(), f"{name}: missing source pair")
    if not header.is_file() or not impl.is_file():
        continue
    h, c = header.read_text(encoding="utf-8-sig"), impl.read_text(encoding="utf-8-sig")
    for text, label in ((h, "header"), (c, "source")):
        check(text.count("{") == text.count("}") and text.count("(") == text.count(")"), f"{name}: unbalanced brackets in {label}")
    methods = re.findall(r"\bA" + name + r"::(\w+)\s*\(", c)
    for method in set(methods):
        check(bool(re.search(r"\b" + method + r"\s*\(", h)), f"{name}: no declaration for {method}")
    includes = re.findall(r'^\s*#include\s+"([^"]+)"', h, re.M)
    check(bool(includes) and includes[-1] == name + ".generated.h", f"{name}: generated header must be final include")

for path in sorted((root / "Tools").glob("*.py")):
    try:
        ast.parse(path.read_text(encoding="utf-8-sig"), filename=str(path))
        check(True, str(path))
    except (SyntaxError, UnicodeError) as exc:
        check(False, f"{path.name}: {exc}")

try:
    data = json.loads((project / "GlobalCommand.uproject").read_text(encoding="utf-8-sig"))
    check(any(m.get("Name") == "GlobalCommand" and m.get("Type") == "Runtime" for m in data["Modules"]), "Missing runtime module")
except (OSError, ValueError, KeyError) as exc:
    check(False, f"Invalid project descriptor: {exc}")

for file in ("Prepare-FinalBuild.ps1", "Build-Vehicles.ps1", "Test-Arenas.ps1", "Package-Windows.ps1", "Build-Installer.ps1", "Build-Release.ps1", "generate_arena_audio.py", "import_arena_audio.py"):
    check((root / "Tools" / file).is_file(), f"Missing release dependency: {file}")

check((root / "Installer" / "GlobalCommand.iss").is_file(), "Missing installer source")
print(json.dumps({"checks": checked, "errors": errors, "scope": "static only; Unreal build and runtime unverified"}, indent=2))
sys.exit(bool(errors))
