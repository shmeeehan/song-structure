#!/usr/bin/env python3
"""Tests the engine, then adds it to the draft page: python3 tools/new_draft.py 0.2 "Longer tail" """
import base64, datetime, json, pathlib, re, subprocess, sys, tempfile

if len(sys.argv) != 3: raise SystemExit(__doc__)
draft, notes = sys.argv[1:]
root = pathlib.Path(__file__).resolve().parent.parent
store = root / "web/page/drafts.json"
drafts = json.loads(store.read_text())
if any(d["id"] == draft for d in drafts): raise SystemExit(f"Draft {draft} already exists. Use a new number so it can be compared.")
wasm = pathlib.Path(tempfile.mkdtemp()) / "engine.wasm"
subprocess.check_call([sys.executable, str(root / "tests/test_sound.py")])
subprocess.check_call([str(root / "web/build_wasm.sh"), str(wasm)])
subprocess.check_call(["node", str(root / "tests/test_browser.js"), str(wasm)])
drafts.insert(0, dict(id=draft, date=datetime.date.today().isoformat(), notes=notes, wasm=base64.b64encode(wasm.read_bytes()).decode()))
store.write_text("[\n" + ",\n".join(json.dumps(d) for d in drafts) + "\n]\n")
info = root / "plugin.json"
if re.fullmatch(r"\d+(\.\d+){1,2}", draft):
    v = draft if draft.count(".") == 2 else draft + ".0"
    info.write_text(re.sub(r'("version": ")[^"]*', r"\g<1>" + v, info.read_text()))
print(f"Draft {draft} added. Publish index.html, drafts.json and loop.wav from web/page.")
