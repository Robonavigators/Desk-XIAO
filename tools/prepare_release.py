#!/usr/bin/env python3
"""Assign the next release version only when firmware inputs have changed."""
import json
import os
import re
import subprocess
from pathlib import Path

FIRMWARE_INPUTS = (
    "Firmware/Desk-XIAO",
    "web/dashboard.html",
    "web/emotions.json",
    "config/TFT_eSPI_User_Setup.h",
)
VERSION = re.compile(r"v([1-9][0-9]{0,5})\.([0-9]{2})")
LEGACY = re.compile(r"dev-[1-9][0-9]*-[0-9a-f]{12}")


def command(*args):
    return subprocess.check_output(args, text=True).strip()


def next_version(previous):
    if previous is None or LEGACY.fullmatch(previous):
        return "v1.00", 100
    match = VERSION.fullmatch(previous)
    if not match:
        raise ValueError(f"Unexpected release tag: {previous}")
    number = int(match[1]) * 100 + int(match[2]) + 1
    if number >= 100_000_000:
        raise ValueError("Version limit reached")
    return f"v{number // 100}.{number % 100:02d}", number


def firmware_changed(previous):
    if previous is None:
        return True
    # Resolve the actual tagged commit, not the current branch tip or last push.
    commit = command("git", "rev-parse", f"{previous}^{{commit}}")
    if subprocess.run(["git", "merge-base", "--is-ancestor", commit, "HEAD"]).returncode:
        raise RuntimeError("Latest release is not an ancestor of this build")
    return bool(command("git", "diff", "--name-only", commit, "HEAD", "--", *FIRMWARE_INPUTS))


def latest_release():
    releases = json.loads(command("gh", "release", "list", "--limit", "100",
                                  "--json", "tagName,isDraft,isPrerelease"))
    if not any(not r["isDraft"] and not r["isPrerelease"] for r in releases):
        return None
    return command("gh", "release", "view", "--json", "tagName", "--jq", ".tagName")


def main():
    previous = latest_release()
    output = Path(os.environ["GITHUB_OUTPUT"])
    if not firmware_changed(previous):
        print("No firmware changes since the latest release.")
        with output.open("a") as f:
            f.write("publish=false\n")
        return

    tag, number = next_version(previous)
    if subprocess.run(["git", "show-ref", "--verify", "--quiet", f"refs/tags/{tag}"]).returncode == 0:
        raise RuntimeError(f"Tag {tag} already exists; refusing to overwrite it")
    header = Path("Firmware/Desk-XIAO/BuildInfo.h")
    header.write_text(
        "#ifndef DESK_XIAO_BUILD_INFO_H\n"
        "#define DESK_XIAO_BUILD_INFO_H\n"
        f"#define DESK_XIAO_BUILD_NUMBER {number}UL\n"
        f'#define DESK_XIAO_BUILD_TAG "{tag}"\n'
        "#endif\n",
        encoding="utf-8",
    )
    history = [f"{previous}..HEAD"] if previous else ["HEAD"]
    changes = command("git", "log", "--format=- %s", *history, "--", *FIRMWARE_INPUTS)
    notes = (
        f"Firmware for the Seeed Studio XIAO ESP32-S3.\n\n"
        "## What's changed\n\n" + (changes or "- Initial firmware release") + "\n\n"
        "## Downloads\n\n"
        "- **Desk-XIAO.bin** — flash over USB at address 0x0.\n"
        "- **Desk-XIAO-OTA.bin** — application-only OTA image.\n"
        "- **Desk-XIAO-Full.ino** — complete Arduino sketch.\n"
        "- **SHA256SUMS.txt** — file checksums.\n\n"
    )
    if previous and LEGACY.fullmatch(previous):
        notes += "Upgrading from a dev build? Flash this version over USB once to enable versioned OTA updates.\n\n"
    notes += "Both sketches passed compilation. Physical hardware testing is still pending.\n"
    Path("dist").mkdir(exist_ok=True)
    Path("dist/RELEASE_NOTES.md").write_text(notes, encoding="utf-8")
    with output.open("a") as f:
        f.write(f"publish=true\ntag={tag}\n")
    print(f"Preparing Desk-XIAO {tag}")


if __name__ == "__main__":
    main()
