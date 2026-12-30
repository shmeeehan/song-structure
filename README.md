# VST template

A starting point for VST3 audio effects for Ableton Live on Windows. It includes a small working filter, sound tests,
a web page for trying drafts, and an automatic Windows build.

## Start a new plugin

1. On this page, click **Use this template → Create a new repository**. Give it a short name such as `tape-stop` and make it Public.
2. If Claude's GitHub app only has access to selected repositories, add the new one in GitHub under **Settings → Applications → Claude → Configure**.
3. Start a new Claude chat with the plugin idea and the link to the new repository.

## How a plugin gets made

1. **Idea:** agree on what it does, its controls and what "done" means.
2. **Drafts:** try versions on a web page. Work stays on the `drafts` branch, and nothing is built for Ableton.
3. **Approval:** pick a draft.
4. **Build:** the approved draft goes to `main`, and GitHub builds and checks the Windows plugin.
5. **Ableton check:** loading, automation, saving and CPU load. Changes to the sound go back to step 2.

## What is where

| File | What it is |
|---|---|
| `src/Engine.h` | All of the sound and the list of controls. Usually the only code to change |
| `src/Plugin.cpp` | Connects the engine to Ableton. Builds its window from the list of controls |
| `plugin.json` | Name, version, colour and identity codes |
| `tests/test_sound.py` | Sound checks. The second half is specific to each effect |
| `web/page/` | The draft page. Builds its knobs from the list of controls |
| `tools/setup.py` | Names a new plugin: `python3 tools/setup.py "Tape Stop" --accent "#ff8a3d"` |
| `tools/new_draft.py` | Tests the engine and adds it to the draft page: `python3 tools/new_draft.py 0.2 "Longer tail"` |

The tools need Python with numpy, g++, clang, lld and Node on Linux. The template is for audio effects. Instruments, which are played with MIDI, need extra work.

**After a plugin is in use, never change** its codes and company in `plugin.json`, or the `id` of a control in `src/Engine.h`. Saved Ableton sets depend on them.

## Licence

Built with [JUCE](https://juce.com), used under the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html).
