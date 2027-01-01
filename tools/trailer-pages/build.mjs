// The list behind the trailers in the viewer's language: which public Apple TV page is a title's, by its name.
// Made from the sitemaps Apple publishes for programs to read (its search is off limits to them: robots.txt), by
// .github/workflows/trailer-pages.yml, every week, into the branch trailer-pages. Usage: node build.mjs <out folder> [last week's folder]
//
// <out>/xxx.txt, xxx = the name's key hashed (FNV-1a, 10 bits): "key m|s id countries" a line, e.g.
//   theodyssey m 6eajl34lcx7px4ru72dciw40r defrit
// and the same under its IMDb id where Wikidata knows both ("tt1375666 m 6loas... defrit"), so that the TV asks nobody else;
// and, for titles not made in English, the language they were made in, from Wikidata too: "tt0245429 o ja" (the player offers that trailer as well).
// The app (src/core/trlang.c: trl_key, trl_list_file) makes the same keys. Same names are many: it checks the page's year and director.
import zlib from 'node:zlib'; import fs from 'node:fs'; import path from 'node:path'; import { promisify } from 'node:util';
const gunzip = promisify(zlib.gunzip), out = process.argv[2]; if (!out) { console.error('usage: node build.mjs <out folder>'); process.exit(2); }
const STORES = new Set('us it fr es mx de pt br ae tr pl nl gr ro se il in jp kr tw dk fi no hu cz sk bg ua hr id vn'.split(' ')); // the countries the app asks
const NAMES = new Set('us gb ca au it fr es mx de at pt br nl se dk no pl'.split(' '));                                          // whose names of a title count
const SPECIAL = { 'ß': 'ss', 'æ': 'ae', 'œ': 'oe', 'ø': 'o', 'ł': 'l', 'đ': 'd', 'ð': 'd', 'þ': 'th', 'ı': 'i', 'ħ': 'h' };
export const key = s => s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[ßæœøłđðþıħ]/g, c => SPECIAL[c]).replace(/[^\x00-\x7f]/g, '')
  .replace(/['’]/g, '').split(/[^a-z0-9]+/).filter(w => w && w !== 'and').join('').slice(0, 80);
export const file = k => { let h = 0x811c9dc5; for (const c of Buffer.from(k)) h = Math.imul(h ^ c, 0x01000193) >>> 0; return (h & 1023).toString(16).padStart(3, '0'); };

const wait = ms => new Promise(r => setTimeout(r, ms));
async function get(u) { // a file that will not come after five tries ends it all: last week's list is better than half a list
  for (let i = 1; ; i++) try { const r = await fetch(u, { headers: { 'User-Agent': 'StremioOrigin-trailer-pages/1.0' }, signal: AbortSignal.timeout(60000) }); if (!r.ok) throw Error('HTTP ' + r.status);
    const b = Buffer.from(await r.arrayBuffer()); return (b[0] === 0x1f ? await gunzip(b) : b).toString('latin1'); }
  catch (e) { if (i === 5) throw Error(`${u}: ${e.message}`); await wait(2000 * i * i); } }

const T = new Map(); // id -> { k, in: countries, names: keys }
const own = s => Buffer.from(s, 'latin1').toString('latin1'); // a copy: a piece cut out of a file keeps all 40 MB of it in memory
const named = slug => { try { slug = decodeURIComponent(slug); } catch {} return own(key(slug)); };
for (const [kind, k] of [['original-show', 's'], ['original-movie', 'm'], ['show', 's'], ['movie', 'm']]) { // (Apple's own are in lists of their own)
  const list = [...(await get(`https://tv.apple.com/sitemaps_tv_index_${kind}_1.xml`)).matchAll(/<loc>(https:\/\/tv\.apple\.com\/[^<]+)<\/loc>/g)].map(m => m[1]); if (list.length < 5) throw Error(`${kind}: only ${list.length} files`);
  const todo = list.slice(0, +process.env.ONLY || list.length), re = new RegExp(`tv\\.apple\\.com/([a-z]{2})/${kind.replace('original-', '')}/([^"/<?]+)/umc\\.cmc\\.([a-z0-9]{1,40})(?=["<?])`, 'g');
  await Promise.all(Array.from({ length: 4 }, async () => { for (let u; (u = todo.shift());) for (const [, c, slug, id] of (await get(u)).matchAll(re)) {
    const st = STORES.has(c), nm = NAMES.has(c); if (!st && !nm) continue; let t = T.get(id); if (!t) T.set(own(id), t = { k, in: new Set(), names: new Set(), last: '' });
    if (st) t.in.add(own(c)); if (nm && slug !== t.last) { t.last = own(slug); const x = named(slug); if (x) t.names.add(x); } } }));
  console.log(kind, list.length, 'files,', T.size, 'titles so far,', (process.memoryUsage().rss / 1e6).toFixed(0), 'MB of memory'); }
if (!process.env.ONLY && T.size < 100000) throw Error(`only ${T.size} titles: not published`);

// Wikidata's IMDb id -> page. When it does not answer, last week's are kept
const ask = async q => JSON.parse(Buffer.from(await get('https://query.wikidata.org/sparql?format=json&query=' + encodeURIComponent(q)), 'latin1').toString('utf8')).results.bindings;
const sparql = async p => (await ask(`SELECT ?i ?a WHERE { ?x wdt:${p} ?a; wdt:P345 ?i }`)).map(b => [b.i.value, b.a.value]);
let known = []; const last = process.argv[3];
try { for (const p of ['P9586', 'P9751']) known.push(...await sparql(p)); if (known.length < 5000 && !process.env.ONLY) throw Error(`only ${known.length}`); }
catch (e) { console.log('::warning::Wikidata:', e.message); known = [];
  if (last && fs.existsSync(last)) for (const f of fs.readdirSync(last)) for (const m of fs.readFileSync(path.join(last, f), 'utf8').matchAll(/^(tt\d+) [ms] ([a-z0-9]+) /gm)) known.push([m[1], 'umc.cmc.' + m[2]]); }
let byId = 0; for (const [i, a] of known) { const t = /^tt\d{5,10}$/.test(i) && T.get(a.replace('umc.cmc.', '')); if (t) { t.names.add(i); byId++; } }
console.log(known.length, 'known to Wikidata,', byId, 'of them in the list');

// the language each was made in. One with English among its languages is left out (IMDb has that trailer); with several others, the one of a country it comes from
const ORIG = 'ja Q5287 JP|ko Q9176 KR|fr Q150 FR|it Q652 IT|es Q1321 ES|de Q188 DE|pt Q5146 PT|zh Q7850,Q9192,Q9186 CN|ru Q7737 RU|tr Q256 TR|pl Q809 PL|nl Q7411 NL|el Q9129,Q36510 GR|ro Q7913 RO|sv Q9027 SE|he Q9288 IL|hi Q1568 IN|da Q9035 DK|fi Q1412 FI|no Q9043,Q25167 NO|hu Q9067 HU|cs Q9056 CZ|sk Q9058 SK|uk Q8798 UA|bg Q7918 BG|hr Q6654 HR|sr Q9299 RS|id Q9240 ID|vi Q9199 VN|fa Q9168 IR|ar Q13955 AE'.split('|').map(x => x.split(' '));
let made = new Map(); const twice = new Set();
try { for (const [tag, qs, c] of ORIG.slice(0, +process.env.LANGS || 99)) { const own = qs.split(',').map(q => 'wd:' + q);
  const rows = await ask(`SELECT DISTINCT ?i WHERE { VALUES ?l { ${own.join(' ')} } ?x wdt:P364 ?l; wdt:P345 ?i. FILTER(STRSTARTS(?i,'tt')) FILTER NOT EXISTS { ?x wdt:P364 wd:Q1860 } FILTER(NOT EXISTS { ?x wdt:P364 ?o. FILTER(?o NOT IN (${own.join(',')})) } || EXISTS { ?x wdt:P495/wdt:P297 '${c}' }) }`);
  for (const { i: { value: i } } of rows) if (!/^tt\d{5,10}$/.test(i)) continue; else if (made.has(i) && made.get(i) !== tag) twice.add(i); else made.set(i, tag);
  console.log('made in', tag, rows.length); }
  for (const i of twice) made.delete(i); if (made.size < 20000 && !process.env.LANGS) throw Error(`only ${made.size}`); }
catch (e) { console.log('::warning::Wikidata, languages:', e.message); made = new Map();
  if (last && fs.existsSync(last)) for (const f of fs.readdirSync(last)) for (const m of fs.readFileSync(path.join(last, f), 'utf8').matchAll(/^(tt\d+) o ([a-z]{2})$/gm)) made.set(m[1], m[2]); }

const files = Array.from({ length: 1024 }, () => []); let lines = 0;
for (const [id, t] of T) { if (!t.in.size || (t.in.size === 1 && t.in.has('us'))) continue; /* (sold in the US alone: in English, which IMDb has) */
  for (const x of t.names) { files[parseInt(file(x), 16)].push(`${x} ${t.k} ${id} ${[...t.in].sort().join('')}\n`); lines++; } }
for (const [i, tag] of made) files[parseInt(file(i), 16)].push(`${i} o ${tag}\n`);
fs.mkdirSync(out, { recursive: true }); let bytes = 0, max = 0;
files.forEach((l, i) => { const s = l.sort().join(''); bytes += s.length; max = Math.max(max, s.length); fs.writeFileSync(path.join(out, i.toString(16).padStart(3, '0') + '.txt'), s); });
console.log(`${T.size} titles, ${lines} names, ${made.size} languages, ${(bytes / 1e6).toFixed(1)} MB, largest file ${(max / 1e3).toFixed(0)} kB`);
