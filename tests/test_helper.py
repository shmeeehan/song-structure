"""Runs the helper against a small stand-in for Live, with plans from the real generator."""
import json, os, pathlib, subprocess, sys, tempfile, wave
root = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / "helper")); sys.dont_write_bytecode = True
import SongStructure as helper

class Clip:
    def __init__(s, t, start, length): s.track, s.start_time, s.length, s.name, s.color, s.warping = t, start, length, "", 0, True
class Track:
    def __init__(s, song, audio): s.song, s.audio, s.name, s.clips = song, audio, "", []
    def create_midi_clip(s, start, length):
        assert not s.audio; s.clips.append(Clip(s, start, length)); return s.clips[-1]
    def create_audio_clip(s, path, start):
        assert s.audio and os.path.isabs(path)
        with wave.open(path) as w: seconds = w.getnframes() / w.getframerate()
        s.clips.append(Clip(s, start, seconds * s.song.tempo / 60)); return s.clips[-1]
class Cue:
    def __init__(s, time, name="1"): s.time, s.name = time, name
class Song:
    def __init__(s, limit=99): s.tempo, s.is_playing, s.tracks, s.cue_points, s.now, s.wanted, s.limit = 100.0, True, [], [], 0.0, 0.0, limit
    current_song_time = property(lambda s: s.now, lambda s, v: setattr(s, "wanted", v))  # arrives one tick late, like Live
    def stop_playing(s): s.is_playing = False
    def add(s, audio):
        if len(s.tracks) >= s.limit: raise RuntimeError("limit")
        s.tracks.append(Track(s, audio)); return s.tracks[-1]
    def create_audio_track(s, i): return s.add(True)
    def create_midi_track(s, i): return s.add(False)
    def is_cue_point_selected(s): return any(abs(c.time - s.now) < 1e-6 for c in s.cue_points)
    def set_or_delete_cue(s):
        assert not s.is_cue_point_selected(), "would delete a locator"; assert not s.is_playing; s.cue_points.append(Cue(s.now))
class Live:
    def __init__(s, song): s._song, s.log = song, []
    def song(s): return s._song
    def show_message(s, t): pass
    def log_message(s, t): s.log.append(t)

def run(plan, song, bad=False):
    folder = tempfile.mkdtemp(); live = Live(song); h = helper.SongStructure(live, folder)
    pathlib.Path(folder, "request.json").write_text(json.dumps({"id": "7", "plan": plan}))
    ticks = 0
    while True:
        song.now = song.wanted; h.update_display(); ticks += 1
        f = pathlib.Path(folder, "status.json")
        if f.exists() and json.loads(f.read_text())["state"] in ("done", "error"): break
        assert ticks < 900
    assert not pathlib.Path(folder, "request.json").exists()
    return json.loads(f.read_text()), ticks, live

plans = json.loads(subprocess.check_output(["node", "-e", """
const S=require('./web/page/structure.js'),o=[];for(const g in S.GENRES)for(const l of['short','standard','long'])for(let n=1;n<6;n++)o.push(S.plan(S.generate(g,l,n),S.GENRES[g].bpm));console.log(JSON.stringify(o))"""], cwd=root))
for plan in plans:
    song = Song(); status, ticks, live = run(plan, song)
    assert status["state"] == "done" and "Note" not in status["text"], (status, live.log)
    assert song.tempo == plan["bpm"] and [t.name for t in song.tracks] == [t["name"] for t in plan["tracks"]]
    for track, wanted in zip(song.tracks, plan["tracks"]):
        assert track.audio == (wanted["type"] == "audio") and len(track.clips) == len(wanted["clips"])
        for c, w in zip(track.clips, wanted["clips"]):
            assert c.start_time == w["beat"] and abs(c.length - w["beats"]) < 0.001 and c.name == w["name"] and c.color == track.color == wanted["color"]
    assert len({t.color for t in song.tracks}) == len(song.tracks), "two tracks share a color"
    assert [(c.time, c.name) for c in song.cue_points] == [(l["beat"], l["name"]) for l in plan["locators"]]
print(len(plans), "plans created exactly, last one in", ticks / 10, "seconds of ticks:", status["text"])

assert "HELPER='%s'" % helper.VERSION in (root / "web/page/index.html").read_text(encoding="utf-8")
assert json.loads((root / "plugin.json").read_text())["version"] == helper.VERSION
song = Song(); song.cue_points = [Cue(plans[0]["locators"][2]["beat"], "mine")]; status, *_ = run(plans[0], song)
assert "mine" in [c.name for c in song.cue_points] and "left as they were" in status["text"]
status, *_ = run(plans[0], Song(limit=4)); assert "4 tracks" in status["text"] and status["state"] == "done", status
status, *_ = run({"bpm": 120, "tracks": 5, "locators": []}, Song()); assert status["state"] == "error"
# A request from before Live opened is thrown away, and a check answers without touching the project.
folder = tempfile.mkdtemp(); request = pathlib.Path(folder, "request.json"); request.write_text(json.dumps({"id": "1", "plan": plans[0]}))
song = Song(); h = helper.SongStructure(Live(song), folder); h.update_display(); assert not song.tracks and not request.exists()
request.write_text(json.dumps({"id": "2", "plan": plans[0]})); os.utime(request, (1, 1)); h.update_display(); h.update_display(); assert not song.tracks
request.write_text('{"id":"3"}'); h.update_display(); s = json.loads(pathlib.Path(folder, "status.json").read_text()); assert s["state"] == "ready" and s["id"] == "3"
real, fails = os.replace, [3]
def busy(a, b):
    if fails[0]: fails[0] -= 1; raise PermissionError
    real(a, b)
os.replace = busy; request.write_text('{"id":"4"}')
for _ in range(6): h.update_display()
os.replace = real; assert json.loads(pathlib.Path(folder, "status.json").read_text())["id"] == "4", "status lost while the file was busy"
print("existing locators, track limits, bad and old requests: all handled safely")
