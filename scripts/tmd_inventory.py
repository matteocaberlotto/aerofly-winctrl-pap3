#!/usr/bin/env python3
"""Read only local Aerofly TMD metadata; emit command/sender identifiers, not aircraft assets."""
import argparse
import json
import re
from pathlib import Path

TOKEN = re.compile(r"<\s*\[([^\]]*)\]\s*\[([^\]]*)\]\s*\[([^\]]*)\]\s*(>)?|>")
INTEREST = re.compile(r"autopilot|autothrottle|flightdirector|mcp|l[na]+v|vnav|vorloc|approach|heading|altitude|airspeed|verticalspeed|speedmode|mach|cmd[ab]|disengage|cws|fdmaster|fdleft|fdright|atarm|panel.?light|backlight", re.I)
FIELDS = {"message", "qualifiers", "value", "input", "type", "events", "event"}

def parse_tmd(text, source, include_all=False):
    stack = []
    controls, senders, inputs = [], [], []
    def finish(node):
        kind, name, data = node
        if kind == "control_message" and "message" in data:
            host = next((p for p in reversed(stack) if p[0].startswith("control_") and p[0] != "control_message"), None)
            controls.append({"file": source, "control": host[1] if host else "", "action": name,
                             "message": data["message"], "qualifiers": data.get("qualifiers"),
                             "value": data.get("value")})
        elif kind == "sender" or kind.startswith("input_"):
            row = {"file": source, "kind": kind, "name": name, **data}
            if include_all or INTEREST.search(" ".join([name, *data.values()])):
                (senders if kind == "sender" else inputs).append(row)
    for match in TOKEN.finditer(re.sub(r"(?m)//[^\n]*", "", text)):
        if match.group(1) is None:
            if stack:
                finish(stack.pop())
            continue
        kind, name, value = (match.group(i).strip() for i in (1, 2, 3))
        if match.group(4):
            if stack and name.lower() in FIELDS:
                stack[-1][2][name.lower()] = value
        else:
            stack.append((kind.lower(), name, {}))
    while stack:
        finish(stack.pop())
    return controls, senders, inputs

def decode_text(path):
    raw = path.read_bytes()
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        return raw.decode("utf-16")
    if b"\0" in raw[:4096]:
        return None
    try:
        return raw.decode("utf-8-sig")
    except UnicodeDecodeError:
        return raw.decode("cp1252", errors="replace")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("aircraft_dir", type=Path)
    parser.add_argument("-o", "--output", type=Path, default=Path("aerofly-tmd-inventory.json"))
    parser.add_argument("--all", action="store_true", help="Include non-autopilot sender/input identifiers")
    args = parser.parse_args()
    root = args.aircraft_dir.resolve()
    if not root.is_dir():
        parser.error("Aircraft directory not found")
    result = {"aircraft_directory": root.name, "files_scanned": [], "skipped": [],
              "controls": [], "senders": [], "inputs": []}
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.suffix.lower() != ".tmd":
            continue
        relative = path.relative_to(root).as_posix()
        try:
            text = decode_text(path)
            if text is None or "<[" not in text:
                result["skipped"].append({"file": relative, "reason": "not readable TMD text"})
                continue
            c, s, i = parse_tmd(text, relative, args.all)
            result["files_scanned"].append(relative)
            result["controls"].extend(c)
            result["senders"].extend(s)
            result["inputs"].extend(i)
        except (OSError, UnicodeError) as exc:
            result["skipped"].append({"file": relative, "reason": type(exc).__name__})
    args.output.write_text(json.dumps(result, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    print(f"{len(result['files_scanned'])} text TMD files; {len(result['controls'])} controls; "
          f"{len(result['senders'])} senders; {len(result['inputs'])} inputs -> {args.output}")
    if not result["controls"]:
        print("WARNING: no control messages found; check the selected aircraft directory and shared base folders.")
if __name__ == "__main__":
    main()
