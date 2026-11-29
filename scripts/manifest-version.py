#!/usr/bin/env python3
import json
import pathlib
import sys


path = pathlib.Path(sys.argv[1])
data = json.loads(path.read_text(encoding="utf-8"))
version = data.get("version")
if not isinstance(version, str) or not version.strip():
    raise SystemExit(f"missing version in {path}")
print(version.strip())
