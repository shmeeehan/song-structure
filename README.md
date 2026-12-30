# Song Structure

A VST3 plugin for Ableton Live 12 on Windows. Pick a genre, generate a song structure with call and response,
then create it in the open project as named tracks, clips and locators.

## Get it

1. Open the **Actions** tab and click the latest run with a green tick.
2. Under **Artifacts**, download **Windows plugin** and extract it.
3. Follow `Install.txt` inside. There are two parts to copy: the plugin, and a helper script that lets it change the project.

## How it works

| File | What it is |
|---|---|
| `web/page/structure.js` | The generator: genres, sections, parts, call and response |
| `web/page/index.html` | The window. The same page works in a browser for trying drafts |
| `src/Plugin.cpp` | Shows the page in Ableton, saves the song with the project and follows the playhead |
| `helper/SongStructure` | The Ableton script that creates tracks, clips and locators |
| `tests/` | `node tests/test_structure.js` and `python3 tests/test_helper.py` |

The plugin and the script talk through two small files in `%APPDATA%\shmeeehan\Song Structure`. Placeholder audio is kept
there too, so do not delete that folder while projects still use the placeholders.

Work happens on the `drafts` branch. Merging into `main` builds the plugin.

**After the plugin is in use, never change** the codes and company in `plugin.json`. Saved Ableton projects depend on them.

## Licence

Built with [JUCE](https://juce.com), used under the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html).
