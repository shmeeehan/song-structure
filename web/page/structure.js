// Song structure generator. Pure logic, no page or plugin code: the draft page, the plugin window and the tests share it.
(function (root) {
// Section roles, in the order used by the part patterns below.
const ROLES = 'abgkudexy';
const NAMES = { a: 'Intro', b: 'Intro B', g: 'Groove', k: 'Break', u: 'Build', d: 'Drop', e: 'Drop', x: 'Outro', y: 'Outro B' };
const LEVEL = { a: [15, 25], b: [30, 42], g: [55, 60], k: [28, 32], u: [40, 85], d: [92, 92], e: [100, 100], x: [50, 40], y: [28, 12] };
const KIND = { a: 'intro', b: 'intro', g: 'groove', k: 'break', u: 'build', d: 'drop', e: 'drop', x: 'outro', y: 'outro' };
// Part patterns, one letter per role: 0 out, 1 in, ? sometimes, h joins halfway, f stops halfway.
// Forms: role + bars. "16/24" means either length.
const GENRES = {
  house: { name: 'House / tech house', bpm: 126, parts: [
    ['Kick', 'kick', '1110f1111'], ['Clap', 'clap', '0110h1110'], ['Hats', 'hats', 'h110h1111'], ['Percussion', 'perc', '?11?0111h'],
    ['Bass', 'bass', '0h10011f0'], ['Chords', 'chord', '00?11?1?0'], ['Vocal', 'vox', '0??11?1?0'], ['Hook', 'lead', '000h11100'], ['Risers and FX', 'riser', '000010000']],
    forms: {
      short: ['a8 b8 u8 d16 k16 u8 e16/24 x16', 'b8 g16 u8 d16 k16/8 u8 e24 x8', 'a16 u8 d24 k8/16 u8 e16 x16'],
      standard: ['a16 b16 u8 d32 k16/24 u8 e32 x16 y16', 'a16 b16 g16 k8/16 u8 d32 k16 u8 e32 x16 y8', 'a32 g16 u8 d32 k24/16 u8 e32 x16'],
      long: ['a16 b16 g16 u8 d32 g16 k24/32 u8 e32 x16 y16', 'a32 b16 u8 d32 k16/24 u8 e32 g16 x16 y16', 'a16 b16 g16 k16 u8 d32 g16 k16/24 u8 e32 x16 y16'] } },
  trance: { name: 'Trance / progressive', bpm: 138, parts: [
    ['Kick', 'kick', '1110h1111'], ['Clap and snare', 'clap', '0110h1110'], ['Hats', 'hats', 'h110h111f'], ['Rolling bass', 'bass', '0h100111f'],
    ['Pad', 'pad', '00?1111?0'], ['Arp', 'arp', '0?1h11110'], ['Lead', 'lead', '000h?1100'], ['Vocal', 'vox', '000??0?00'], ['Risers and FX', 'riser', '000010000']],
    forms: {
      short: ['a8 b16 k16 u8 d32 k8 e16 x16', 'b16 g16 k16 u8/16 d32 x16 y8', 'b8 g16 k24/16 u8 d16 e16 x16'],
      standard: ['a32 b16 g16 k32 u16 d32 e16/32 x16 y16', 'a16 b32 g16 k24/32 u16 d32 g16 e32 x16 y16', 'a16 b16 g32 k16 g16 k24 u8/16 d32 e16 x16 y16'],
      long: ['a32 b32 g32 k32 u16 d32 e32 x32 y16/32', 'a32 b16 g32 k16 g16 k32 u16 d32 e32 x16 y32', 'a32 b16 g16 k16/24 u8 d32 g16 k32 u16 e32 x16 y32'] } },
  dubstep: { name: 'Dubstep / bass', bpm: 140, parts: [
    ['Drums', 'drums', '0h10011f0'], ['Hats', 'hats', '0110h111h'], ['Sub', 'sub', '0h1001110'], ['Bass A', 'bass', '00?0011?0'],
    ['Bass B', 'growl', '00000h100'], ['Pad', 'pad', '11?110011'], ['Lead', 'lead', '0?0110?00'], ['Vocal', 'vox', '???11?000'], ['Risers and FX', 'riser', '000010000']],
    forms: {
      short: ['a8 u8 d16 e16 k16 u8 e16 y8', 'a16 u8 d16 k8/16 u8 e16 x8', 'b8 u8 d32 k16/8 u8 e16 y8'],
      standard: ['a16 b8/16 u8 d16 e16 k16 u8 d16 e16 x16', 'a8 b16 u8 d32 k24/16 u8 e32 x8 y8', 'a16 u16 d16 e16 k16 u8/16 d16 e16 y16'],
      long: ['a16 b16 u8 d16 e16 g16 k16 u16 d16 e16 x16 y16', 'a32 b16 u8 d32 k32/24 u8 e32 x16 y16', 'a16 b16 u8 d32 k16 u8 d16 e16 k8/16 u8 e16 x16'] } },
  dnb: { name: 'Drum and bass', bpm: 174, parts: [
    ['Break', 'drums', 'h110h1111'], ['Hats and ride', 'hats', '1110h111f'], ['Sub', 'sub', '00100111f'], ['Reese bass', 'bass', '0?1001110'],
    ['Pad', 'pad', '11?11?011'], ['Stabs', 'chord', '00?h01?00'], ['Lead', 'lead', '000h1?100'], ['Vocal', 'vox', '0??1?0?00'], ['Risers and FX', 'riser', '000010000']],
    forms: {
      short: ['a16 u16 d32 k16 u8 e32 y8', 'b16 u8 d32 k16/24 u8 e32 x16', 'a8 b8 u8 d32 k16 u16/8 e32 x8'],
      standard: ['a32 u16 d32 e16 k16/32 u16 e32 x32', 'a16 b16 u16 d32 k32 u16 e32 x16 y16', 'a16 b16 u8 d32 g16 k16/24 u8 d32 e16 x16 y16'],
      long: ['a32 b16 u16 d32 e32 k32 u16 d32 e16/32 x16 y16', 'a32 b16 u16 d32 g16 k32 u16 d32 e32 x32', 'a16 b32 u16 d32 e16 k16/32 u16 e32 g16 x16 y16'] } },
};
// What happens in the last bars before a section of each kind.
const CUES = {
  drop: ['Cut everything for the last beat, then hit', 'Pull the kick for the last bar', 'Snare roll over 4 bars, silent last half bar', 'Vocal line alone in the last bar', 'Filter the build up, then a one-beat gap'],
  break: ['Crash and long reverb tail as the drums stop', 'Fade the bass over the last 4 bars', 'Downlifter, kick out on the last beat', 'Tease the hook quietly in the last 4 bars'],
  build: ['Riser starts, low end filtered away', 'Snare enters on quarter notes, doubling every 4 bars', 'Open the filter on the chords', 'Loop the vocal shorter and shorter'],
  groove: ['One-bar drum fill and a crash', 'Bring the bass in with a short fill', 'Reverse cymbal into the first beat'],
  intro: ['Short fill, then the next drum layer', 'Hat roll in the last bar', 'Filter opens slowly over 8 bars'],
  outro: ['Crash, then drop the melody', 'Take the bass out over 8 bars', 'Strip one layer every 8 bars'] };
const DROP_B = ['New bass pattern, same drums', 'Swap in the second bass sound', 'Add a counter melody', 'Drum pattern switches up'];

// One color per track, by kind of part.
const COLORS = { kick: '#ff6b5e', drums: '#ff6b5e', clap: '#ffa14a', hats: '#f7d154', perc: '#c3d957', sub: '#5b86ff', bass: '#5ab4ff', growl: '#4fd6e0',
  chord: '#c77dff', pad: '#8f96ff', arp: '#3fd0b0', lead: '#ff7ec3', vox: '#58cc72', riser: '#b9bec9' };
const color = (song, i) => COLORS[GENRES[song.genre].parts[i][1]];
// Parts that start as audio tracks, ready for samples: drums and FX. Kept by kind, so the choice carries across genres.
const AUDIO = { kick: true, clap: true, hats: true, perc: true, drums: true, riser: true };
const isAudio = (song, i) => !!(song.audio || AUDIO)[GENRES[song.genre].parts[i][1]];

// Call and response: [who calls, who answers] by genre and section, and how many bars each gets.
const TALK = {
  house: { groove: ['vox perc', 'chord perc'], break: ['vox chord', 'chord vox'], drop: ['lead vox', 'lead chord', 'vox lead', 'chord lead'] },
  trance: { break: ['vox arp', 'arp lead', 'vox lead'], drop: ['lead arp', 'lead vox', 'arp lead'] },
  dubstep: { groove: ['bass vox'], break: ['vox lead', 'lead vox'], drop: ['bass growl', 'bass lead', 'growl bass', 'vox bass'] },
  dnb: { groove: ['bass vox', 'vox chord'], break: ['vox lead', 'lead vox'], drop: ['bass chord', 'bass lead', 'lead chord', 'vox bass'] } };
const TURNS = { drop: ['2+2', '2+2', '1+1', '3+1', '4+4'], break: ['4+4', '2+2'], groove: ['2+2', '3+1'] };
// The job of each kind of section, for someone building the song around it.
const JOB = {
  intro: 'Set the groove and give away one hint of the main idea. Save the rest.',
  groove: 'Settle in. Show a small piece of the hook so the drop feels familiar.',
  break: 'Take the drums away and let the melody or vocal say the main idea clearly.',
  build: 'Raise tension by adding rhythm and removing low end. No new ideas here.',
  drop: 'The payoff. State one idea, repeat it, and change one thing every 8 bars.',
  outro: 'Take layers away one at a time. Let the last idea ring out.' };

function random(seed) { // the same seed always gives the same song
  let s = (seed * 2654435761) >>> 0 || 1;
  return () => { s = (s + 0x6D2B79F5) >>> 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296 };
}
function label(sections) { // names and numbers follow the order, so they stay right after edits
  const count = {}, total = {};
  const joined = i => i > 0 && sections[i].kind === 'drop' && sections[i - 1].kind === 'drop';
  sections.forEach((s, i) => { if (!joined(i)) total[s.role === 'e' ? 'd' : s.role] = (total[s.role === 'e' ? 'd' : s.role] || 0) + 1 });
  let part = 0;
  sections.forEach((s, i) => { const r = s.role === 'e' ? 'd' : s.role;
    if (joined(i)) { s.name = NAMES.d + ' ' + count.d + 'BCDEFGH'[Math.min(part++, 6)]; return }
    part = 0; count[r] = (count[r] || 0) + 1;
    s.name = NAMES[r] + (r === 'd' || total[r] > 1 ? ' ' + count[r] : '') });
  return sections;
}
function generate(genre, length, seed, audio = AUDIO) {
  const g = GENRES[genre], rnd = random(seed), forms = g.forms[length], pick = a => a[Math.floor(rnd() * a.length)];
  const form = forms[seed % forms.length];
  const sections = form.split(' ').map((t, i, all) => {
    const role = t[0], kind = KIND[role], bars = +pick(t.slice(1).split('/')), last = (all[i - 1] || '')[0];
    const parts = g.parts.map(p => { let c = p[2][ROLES.indexOf(role)]; if (c === '?') c = rnd() < .5 ? '1' : '0'; return { 0: 'off', 1: 'full', h: 'late', f: 'early' }[c] });
    const cue = !i ? 'Start with one clear element' : kind === 'drop' && 'de'.includes(last) ? pick(DROP_B) : pick(CUES[kind]);
    return { role, kind, bars, parts, cue, energy: LEVEL[role].slice() };
  });
  let before = '';
  for (const s of sections) { // every drop gets a conversation; other sections only when both parts are there anyway
    const at = k => g.parts.findIndex(p => p[1] === k);
    let pairs = (TALK[genre][s.kind] || []).map(x => x.split(' '));
    pairs = s.kind === 'drop' ? pairs.filter(x => x.join() !== before) : pairs.filter(x => x.every(k => s.parts[at(k)] !== 'off'));
    if (!pairs.length) continue;
    const pair = pick(pairs); s.talk = { call: at(pair[0]), answer: at(pair[1]), turns: pick(TURNS[s.kind]) };
    if (s.kind === 'drop') { before = pair.join(); for (const k of pair) s.parts[at(k)] = 'full';
      for (const k of ['lead', 'vox', 'growl']) if (at(k) >= 0 && !pair.includes(k)) s.parts[at(k)] = 'off' } // nobody talks over them
  }
  return { genre, length, seed, audio: { ...audio }, sections: label(sections) };
}
const totalBars = song => song.sections.reduce((n, s) => n + s.bars, 0);
// The bars a part plays in a section, or null.
const span = (s, i) => ({ off: null, full: [0, s.bars], late: [s.bars / 2, s.bars], early: [0, s.bars / 2] })[s.parts[i]];
// Whose turn it is: the bars [from, to, turn] a part plays in a section, turn being 'call', 'answer' or ''.
function blocks(s, i) {
  const r = span(s, i), t = s.talk; if (!r) return [];
  if (!t || (i !== t.call && i !== t.answer)) return [[...r, '']];
  const o = span(s, i === t.call ? t.answer : t.call); if (!o) return [[...r, '']];
  const lo = Math.max(r[0], o[0]), hi = Math.min(r[1], o[1]); if (hi <= lo) return [[...r, '']];
  const out = [], me = i === t.call ? 'call' : 'answer'; const turns = t.turns.split('+').map(Number);
  if (r[0] < lo) out.push([r[0], lo, '']);
  for (let b = lo, c, a; b < hi; b += c + a) { // a short last phrase is shared evenly, so no call goes unanswered
    [c, a] = turns; if (c + a > hi - b) c = a = (hi - b) / 2;
    out.push(me === 'call' ? [b, b + c, me] : [b + c, b + c + a, me]);
  }
  if (r[1] > hi) out.push([hi, r[1], '']);
  return out;
}
// What the helper script gets: everything in beats, neighbouring clips kept apart so each section can be edited alone.
function plan(song, bpm) {
  let at = 0; const g = GENRES[song.genre], locators = [], tracks = g.parts.map((p, i) => ({ name: p[0], type: isAudio(song, i) ? 'audio' : 'midi', color: parseInt(color(song, i).slice(1), 16), clips: [] }));
  for (const s of song.sections) { locators.push({ beat: at * 4, name: s.name });
    tracks.forEach((t, i) => { for (const r of blocks(s, i)) t.clips.push({ beat: (at + r[0]) * 4, beats: (r[1] - r[0]) * 4, name: s.name + (r[2] ? ' ' + r[2] : ''), kind: s.kind }) }); at += s.bars }
  locators.push({ beat: at * 4, name: 'End' });
  return { version: 1, bpm, tracks, locators };
}
const api = { GENRES, generate, label, totalBars, span, blocks, plan, isAudio, color, JOB };
if (typeof module !== 'undefined') module.exports = api; else root.Structure = api;
})(this);
