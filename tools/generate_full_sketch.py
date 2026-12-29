#!/usr/bin/env python3
"""Generate the single-file Arduino sketch from the maintained firmware."""
import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Firmware" / "Desk-XIAO"
LOCAL_INCLUDE = re.compile(r'(?m)^[ \t]*#include[ \t]+"([^"\n]+)"[ \t]*$')
FUNCTION = re.compile(r'(?m)^((?:static )?[A-Za-z_][\w:*&<> ]*? +[A-Za-z_]\w*\([^{};]*?\))\s*\{')
DEFAULT = re.compile(r'\s*=\s*(?:"(?:\\.|[^"\\])*"|[^,)]+)')


def generate():
    sections = [
        "// Desk-XIAO - single-file release sketch\n"
        "// Generated from Firmware/Desk-XIAO; edit the modular source instead.\n"
        "// Board: XIAO ESP32-S3. Libraries and TFT_eSPI setup: see README.\n"
        "// https://github.com/Robonavigators/Desk-XIAO\n"
        "/*\n" + (ROOT / "LICENSE").read_text(encoding="utf-8").rstrip() + "\n*/\n",
        "#include <Arduino.h>\n",
    ]
    emitted = set()
    visiting = set()

    def emit(path):
        if path in emitted:
            return
        if path in visiting:
            raise ValueError(f"Circular local include: {path.name}")
        visiting.add(path)
        source = path.read_text(encoding="utf-8")
        for name in LOCAL_INCLUDE.findall(source):
            dependency = SOURCE / name
            if not dependency.is_file() or dependency.suffix != ".h":
                raise ValueError(f"Unexpected local include in {path.name}: {name}")
            emit(dependency)
        source = LOCAL_INCLUDE.sub("", source).strip()
        # Arduino's sketch preprocessor otherwise inserts prototypes before
        # private types and namespaces exist. Keep declarations in their
        # original scope, with default arguments left on the definitions.
        if path.suffix in (".cpp", ".ino") and path.name not in (
            "Dashboard.cpp", "Certificates.cpp"
        ):
            source = FUNCTION.sub(
                lambda match: DEFAULT.sub("", match.group(1)) + ";\n" + match.group(0),
                source,
            )
        sections.append(f"// ===== {path.name} =====\n\n{source}\n")
        visiting.remove(path)
        emitted.add(path)

    for path in sorted(SOURCE.glob("*.h")):
        emit(path)
    emit(SOURCE / "State.cpp")
    for path in sorted(SOURCE.glob("*.cpp")):
        emit(path)
    emit(SOURCE / "Desk-XIAO.ino")
    return "\n".join(sections)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(generate(), encoding="utf-8")
