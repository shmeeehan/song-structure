#!/usr/bin/env python3
"""Turns a fresh copy of the template into a new plugin. Run once, before the first draft.

    python3 tools/setup.py "Tape Stop" --accent "#ff8a3d" --categories "Fx Delay"
"""
import argparse, hashlib, html, json, pathlib, re

root = pathlib.Path(__file__).resolve().parent.parent
a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument("name"); a.add_argument("--accent", default="#5ad1b8"); a.add_argument("--categories", default="Fx")
a = a.parse_args()
if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 -]{1,30}", a.name): raise SystemExit("Name: 2 to 31 letters, digits, spaces or hyphens.")
if not re.fullmatch(r"#[0-9a-fA-F]{6}", a.accent): raise SystemExit("Accent: a colour such as #ff8a3d.")

info = json.loads((root / "plugin.json").read_text())
old = info["name"]
# A four-character code unique to this plugin: one capital, then three lower-case letters.
digest = hashlib.sha256(a.name.lower().encode()).digest()
code = chr(65 + digest[0] % 26) + "".join(chr(97 + b % 26) for b in digest[1:4])
info.update(name=a.name, version="0.1.0", accent=a.accent.lower(), pluginCode=code, categories=a.categories)
(root / "plugin.json").write_text(json.dumps(info, indent=2) + "\n")

page = root / "web/page/index.html"
s = page.read_text().replace(html.escape(old), html.escape(a.name))
s = re.sub(r"--accent:#[0-9a-fA-F]{6}", "--accent:" + a.accent.lower(), s)
page.write_text(s)
(root / "web/page/drafts.json").write_text("[]\n")
(root / "README.md").write_text(f"""# {a.name}

A VST3 effect for Ableton Live on Windows. Describe it here.

## Get the plugin

1. Open the **Actions** tab and click the latest run with a green tick.
2. Under **Artifacts**, download **Windows plugin** and extract it.
3. With Ableton closed, move `{a.name}.vst3` into `C:\\Program Files\\Common Files\\VST3`.
4. In Ableton's plug-in settings, turn on **VST3 System Folders** and rescan.

## Change it

All of the sound and the list of controls are in `src/Engine.h`. Drafts are tried on a web page first
(`python3 tools/new_draft.py 0.2 "What changed"`), on the `drafts` branch. Merging into `main` builds the plugin.

## Licence

Built with [JUCE](https://juce.com), used under the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html).
""")
print(f"Ready: {a.name}, plugin code {code}. Next: change src/Engine.h.")
