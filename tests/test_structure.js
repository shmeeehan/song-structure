// Checks every genre and length over 300 variations.
const S = require('../web/page/structure.js'), ok = (c, m) => { if (!c) throw Error(m) };
const mins = { short: [2, 3.7], standard: [3.5, 6.8], long: [4.6, 8.8] };
for (const g in S.GENRES) for (const l in mins) {
  const seen = new Set; let lo = 99, hi = 0, prev, same = 0;
  for (let n = 1; n <= 300; n++) {
    const s = S.generate(g, l, n), T = S.totalBars(s), m = T * 240 / S.GENRES[g].bpm / 60, at = `${g} ${l} ${n}`;
    lo = Math.min(lo, m); hi = Math.max(hi, m);
    const key = JSON.stringify(s.sections); seen.add(key); if (key === prev) same++; prev = key;
    ok(key === JSON.stringify(S.generate(g, l, n).sections), at + ' not repeatable');
    ok(s.sections.every(x => x.bars % 8 === 0), at + ' phrase length');
    ok(m >= mins[l][0] && m <= mins[l][1], at + ' minutes ' + m);
    ok(new Set(s.sections.map(x => x.name)).size === s.sections.length, at + ' names ' + s.sections.map(x => x.name));
    ok(s.sections[0].kind === 'intro' && s.sections.at(-1).kind === 'outro', at + ' ends');
    s.sections.forEach((x, i) => { ok(x.kind !== 'build' || s.sections[i + 1].kind === 'drop', at + ' build goes nowhere'); ok(x.parts.some(p => p !== 'off'), at + ' empty ' + x.name) });
    for (const x of s.sections) { // turns alternate without overlap or gaps, and every drop has them
      ok(x.kind !== 'drop' || x.talk, at + ' drop without call and response'); if (!x.talk) continue;
      const t = x.talk; ok(t.call !== t.answer && t.call >= 0 && t.answer >= 0, at + ' pair');
      ok(x.kind !== 'drop' || S.GENRES[g].parts.every((p, i) => !['lead', 'vox', 'growl'].includes(p[1]) || i === t.call || i === t.answer || x.parts[i] === 'off'), at + ' third voice');
      const c = S.blocks(x, t.call).filter(b => b[2]), a = S.blocks(x, t.answer).filter(b => b[2]);
      ok(c.length && c.length === a.length && c.every((b, i) => b[1] === a[i][0] && (!c[i + 1] || a[i][1] === c[i + 1][0]) && b[1] > b[0] && a[i][1] <= x.bars), at + ' turns ' + x.name);
    }
    const p = S.plan(s, 120); ok(p.locators.at(-1).beat === T * 4 && p.tracks.every(t => t.clips.every(c => c.beats > 0 && c.beat + c.beats <= T * 4)), at + ' plan');
  }
  ok(!same, g + l + ' repeated in a row'); ok(seen.size > 40, g + l + ' too few variations ' + seen.size);
  const a = S.plan(S.generate(g, l, 1), 120).tracks.filter(t => t.type === 'audio').map(t => t.name);
  ok(a.join() === { house: 'Kick,Clap,Hats,Percussion,Risers and FX', trance: 'Kick,Clap and snare,Hats,Risers and FX', dubstep: 'Drums,Hats,Risers and FX', dnb: 'Break,Hats and ride,Risers and FX' }[g], g + ' default audio ' + a);
  ok(S.plan(S.generate(g, l, 1, { bass: true }), 120).tracks.filter(t => t.type === 'audio').length === 1, g + ' chosen audio');
  console.log(g.padEnd(8), l.padEnd(9), lo.toFixed(1), 'to', hi.toFixed(1), 'min,', seen.size, 'variations');
}
