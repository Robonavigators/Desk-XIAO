#!/usr/bin/env python3
"""Check that the compiled application fits both OTA slots."""
import csv
import sys
from pathlib import Path

def amount(value):
    value = value.strip()
    if value[-1:].upper() in ("K", "M"):
        return int(value[:-1], 0) * (1024 if value[-1:].upper() == "K" else 1048576)
    return int(value, 0)

table, binary = map(Path, sys.argv[1:])
slots = {}
has_otadata = False
with table.open() as stream:
    for row in csv.reader(line for line in stream if line.strip() and not line.lstrip().startswith("#")):
        if len(row) < 5:
            continue
        _, type_, subtype, _, size = (v.strip() for v in row[:5])
        if type_ in ("app", "0", "0x00") and subtype in ("ota_0", "ota_1"):
            slots[subtype] = amount(size)
        if type_ in ("data", "1", "0x01") and subtype in ("ota", "0", "0x00"):
            has_otadata = amount(size) >= 8192
size = binary.stat().st_size
if not has_otadata or set(slots) != {"ota_0", "ota_1"} or not size or size > min(slots.values()):
    raise SystemExit(f"Unsafe OTA partition layout: slots={slots}, data={has_otadata}, binary={size}")
print(f"OTA application {size} bytes fits both slots: {slots}")
