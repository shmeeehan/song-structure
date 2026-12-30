"""Song Structure helper for Ableton Live 12.

Runs inside Live. The Song Structure plugin leaves a request file, and this script creates the tracks,
clips and locators it describes. It only ever adds: it never deletes or renames anything already in the project.
"""
import json
import os
import time
import traceback

VERSION = "0.3.0"
COLORS = {"intro": 0xA9B4C6, "groove": 0x6FD0C0, "break": 0xB9A5F5, "build": 0xF6CF5C, "drop": 0xFF7D66, "outro": 0xA9B4C6}
RATE = 44100


def default_folder():
    return os.path.join(os.environ.get("APPDATA") or os.path.expanduser("~"), "shmeeehan", "Song Structure")


def silent_wav(folder, seconds):
    """Path of a silent mono file of this length. Live has no empty audio clip, so placeholders need a real file."""
    frames = int(round(seconds * RATE))
    path = os.path.join(folder, "silence-%d.wav" % frames)
    size = frames * 2
    if os.path.exists(path) and os.path.getsize(path) == 44 + size:
        return path
    n = lambda value, width: int(value).to_bytes(width, "little")
    with open(path, "wb") as f:
        f.write(b"RIFF" + n(36 + size, 4) + b"WAVEfmt " + n(16, 4) + n(1, 2) + n(1, 2) + n(RATE, 4) + n(RATE * 2, 4)
                + n(2, 2) + n(16, 2) + b"data" + n(size, 4))
        f.write(bytes(size))
    return path


class SongStructure(object):
    def __init__(self, c_instance, folder=None):
        self.live = c_instance
        self.folder = folder or default_folder()
        self.request = os.path.join(self.folder, "request.json")
        self.job = None
        self.id = None
        self.unsent = None
        os.makedirs(self.folder, exist_ok=True)
        self._drop_request()  # never act on something left over from before Live started
        self.live.show_message("Song Structure helper %s is ready" % VERSION)

    # ---- called by Live ----
    def update_display(self):
        """About ten times a second, on the thread that may change the project. Does one small step each time."""
        try:
            if self.unsent:
                self._send()
            if self.job is None:
                self._look()
            else:
                next(self.job)
        except StopIteration:
            self.job = None
        except Exception as error:
            self.job = None
            self.live.log_message("Song Structure: " + traceback.format_exc())
            self._status("error", "Ableton stopped it: %s" % error)

    def disconnect(self):
        self.job = None

    def build_midi_map(self, handle):
        pass

    def refresh_state(self):
        pass

    # ---- messages to and from the plugin ----
    def _drop_request(self):
        try:
            os.remove(self.request)
        except OSError:
            pass

    def _look(self):
        if not os.path.exists(self.request):
            return
        fresh = abs(time.time() - os.path.getmtime(self.request)) < 15
        try:
            with open(self.request, encoding="utf-8") as f:
                message = json.load(f)
        except OSError:  # still being written: look again next time
            return
        except ValueError:
            message = None
        self._drop_request()
        if not fresh or not isinstance(message, dict):
            return
        self.id = message.get("id")
        if message.get("plan"):
            self._status("working", "Creating tracks")
            self.job = self._create(message["plan"])
        else:
            self._status("ready", "Helper connected")

    def _status(self, state, text):
        self.unsent = {"id": self.id, "state": state, "text": text, "version": VERSION}
        self._send()
        if state in ("done", "error"):
            self.live.show_message("Song Structure: " + text)

    def _send(self):
        temporary = os.path.join(self.folder, "status.tmp")
        try:
            with open(temporary, "w", encoding="utf-8") as f:
                json.dump(self.unsent, f)
            os.replace(temporary, os.path.join(self.folder, "status.json"))
            self.unsent = None
        except OSError:  # the plugin is reading it at this instant: try again on the next step
            pass

    # ---- the work, one step per yield ----
    def _create(self, plan):
        song = self.live.song()
        if song.is_playing:
            song.stop_playing()
            yield
        song.tempo = float(plan["bpm"])
        yield
        problems = []
        clips = 0
        for index, wanted in enumerate(plan["tracks"]):
            audio = wanted["type"] == "audio"
            try:
                track = song.create_audio_track(-1) if audio else song.create_midi_track(-1)
            except Exception as error:  # Intro and Lite allow only a few tracks
                self.live.log_message("Song Structure: %s" % error)
                problems.append("Ableton would not add more than %d tracks" % index)
                break
            track.name = wanted["name"]
            failed = 0
            for item in wanted["clips"]:
                try:
                    clip = self._clip(song, track, audio, float(item["beat"]), float(item["beats"]), plan["bpm"])
                    clip.name = item["name"]
                    clip.color = COLORS.get(item["kind"], 0xFFFFFF)
                    clips += 1
                except Exception:
                    failed += 1
                    self.live.log_message("Song Structure: " + traceback.format_exc())
            if failed:
                problems.append("%d clips missing on %s" % (failed, wanted["name"]))
            self._status("working", "Created %s" % wanted["name"])
            yield
        tracks = index if problems and "would not add" in problems[-1] else len(plan["tracks"])

        made = 0
        kept = 0
        for item in plan["locators"]:
            beat = float(item["beat"])
            if any(abs(cue.time - beat) < 0.01 for cue in song.cue_points):
                kept += 1  # one of the user's own: leave it alone
                continue
            song.current_song_time = beat
            for _ in range(20):  # the playhead arrives a moment later
                yield
                if abs(song.current_song_time - beat) < 0.01:
                    break
            if abs(song.current_song_time - beat) >= 0.01 or song.is_cue_point_selected():
                continue
            song.set_or_delete_cue()
            yield
            for cue in song.cue_points:
                if abs(cue.time - beat) < 0.01:
                    cue.name = item["name"]
                    made += 1
                    break
        song.current_song_time = 0.0
        if made + kept < len(plan["locators"]):
            problems.append("%d locators missing" % (len(plan["locators"]) - made - kept))
        if kept:
            problems.append("%d locators you already had were left as they were" % kept)
        text = "Created %d tracks, %d clips and %d locators" % (tracks, clips, made)
        self._status("done", text + (". Note: " + "; ".join(problems) if problems else ""))

    def _clip(self, song, track, audio, beat, beats, bpm):
        if not audio:
            return track.create_midi_clip(beat, beats)
        clip = track.create_audio_clip(silent_wav(self.folder, beats * 60.0 / float(bpm)), beat)
        clip.warping = False  # keeps the placeholder at its exact length
        return clip


def create_instance(c_instance):
    return SongStructure(c_instance)
