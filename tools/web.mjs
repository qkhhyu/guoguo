// 手机传内容用的网页 firmware/web/transfer.html
//   node tools/web.mjs           开一个假玩具，用静音的浏览器像家长一样操作一遍，截图存到 build/shots/
//   node tools/web.mjs --pack    只打包：放进小草莓和月亮的画，压缩成 build/web/transfer_page.h，编译进固件
//   node tools/web.mjs --serve   只开假玩具，自己用浏览器看
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { gzipSync } from 'node:zlib';
import { UI_ART } from '../art/ui_art.mjs';

const root = join(dirname(fileURLToPath(import.meta.url)), '..'), at = (...p) => join(root, ...p), wait = (ms) => new Promise(r => setTimeout(r, ms));
const art = (name) => UI_ART.find(a => a[0] === name)[4].replace(/\s*\n\s*/g, '');
const page = () => readFileSync(at('firmware/web/transfer.html'), 'utf8').replace('<!--FRIEND-->', () => art('strawberry_pick')).replace('<!--MOON-->', () => art('moon_disc'));
mkdirSync(at('build/web'), { recursive: true });

if (process.argv.includes('--pack')) {
  const gz = gzipSync(page(), { level: 9 }), file = at('build/web/transfer_page.h');
  const text = `// 由 tools/web.mjs 生成，不要手改\n#pragma once\n#include <cstdint>\nstatic const uint8_t kTransferPage[] = {${[...gz].join(',')}};\n`;
  if (!existsSync(file) || readFileSync(file, 'utf8') !== text) writeFileSync(file, text);
  console.log(`传内容的网页 ${(gz.length / 1024).toFixed(1)} KB`);
  process.exit(0);
}

// 图片文件分两段：前面一张普通的 JPEG，后面是给玩具看的点。格式见 firmware/board/content.h，这个和 content.cc 的 Front 一样
function split(file) {
  const end = file.length - 8, [w, h] = end > 0 && file.toString('latin1', end + 4) === 'R565' ? [file.readUInt16LE(end), file.readUInt16LE(end + 2)] : [0, 0], front = end - w * h * 2;
  return w && h && Math.max(w, h) <= 1080 && w * h <= 1080 * 360 && front > 0 ? { w, h, jpeg: file.subarray(0, front), dots: file.subarray(front, end) } : { jpeg: file };
}

// ---------- 假玩具：接口和 firmware/board/transfer.cc 一样，文件放在内存里 ----------
function toy(port = 0) {
  const card = new Map(), t = { card, code: '4071', free: 29.8e9, slow: 0, hits: [] };
  const allowed = (p) => /^(stories\/[^\\/:*?"<>|\0-\x1f]+\.(mp3|wav|jpg)|photos\/[^\\/:*?"<>|\0-\x1f]+\.jpe?g)$/i.test(p) && !/\/[. ]/.test(p) && Buffer.byteLength(p) <= 200;
  const isImage = (p) => /\.jpe?g$/i.test(p), find = (p) => [...card.keys()].find(k => k.toLowerCase() === p.toLowerCase());      // 存储卡不分大小写
  t.server = createServer(async (req, res) => {
    const u = new URL(req.url, 'http://toy'), q = (k) => u.searchParams.get(k) ?? '', path = q('path'), parts = [];
    const end = (status, body, type = 'text/plain; charset=utf-8') => { res.writeHead(status, { 'Content-Type': type, 'Cache-Control': 'no-store' }); res.end(body); };
    t.hits.push(req.method + ' ' + u.pathname);
    for await (const c of req) { parts.push(c); if (t.slow) await wait(t.slow); }
    const body = Buffer.concat(parts);
    if (u.pathname === '/') return end(200, page(), 'text/html; charset=utf-8');
    if (!u.pathname.startsWith('/api/')) return end(404, 'Nothing matches the given URI');
    if (q('k') !== t.code) return end(403, '口令不对');
    const list = (dir) => [...card].filter(([k]) => k.startsWith(dir + '/')).map(([k, v]) => ({ name: k.slice(dir.length + 1), size: v.length }));
    if (u.pathname === '/api/list') return end(200, JSON.stringify({ total: 31.9e9, free: t.free, stories: list('stories'), photos: list('photos') }), 'application/json');
    if (u.pathname === '/api/rename') {
      if (!allowed(path) || !allowed(q('to'))) return end(400, '名字不行，换一个试试');
      if (find(q('to'))) return end(409, '已经有同名的了');
      if (!find(path)) return end(404, '没有这个文件');
      card.set(q('to'), card.get(find(path))); card.delete(find(path));
      return end(200, 'ok');
    }
    if (req.method === 'PUT') {
      if (!allowed(path) || !body.length) return end(400, '文件名不行，换一个试试');
      if (isImage(path) && body.length > 400 * 1024 + 1080 * 360 * 2 + 8) return end(413, '图片太大了');
      if (find(path)) card.delete(find(path));
      card.set(path, body);
      return end(200, 'ok');
    }
    if (!allowed(path) || !find(path)) return end(404, '没有这个文件');
    if (req.method === 'DELETE') { card.delete(find(path)); return end(200, 'ok'); }
    const file = card.get(find(path));
    end(200, isImage(path) ? split(file).jpeg : file, isImage(path) ? 'image/jpeg' : 'audio/mpeg');      // 后面是给玩具看的，不发给手机
  });
  return new Promise(r => t.server.listen(port, '127.0.0.1', () => { t.url = `http://127.0.0.1:${t.server.address().port}/`; r(t); }));
}
if (process.argv.includes('--serve')) { const t = await toy(8018); console.log(`${t.url}?k=${t.code}`); await new Promise(() => {}); }

// ---------- 浏览器 ----------
const EDGE = process.env.GUOGUO_BROWSER || 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe';
async function browser() {
  const home = mkdtempSync(join(tmpdir(), 'guoguo-')), proc = spawn(EDGE, ['--headless=new', '--mute-audio', '--no-first-run', '--remote-debugging-port=0', '--user-data-dir=' + home, 'about:blank'], { stdio: 'ignore' });
  const port = join(home, 'DevToolsActivePort');
  for (let i = 0; i < 100 && !existsSync(port); i++) await wait(100);
  const tab = (await (await fetch(`http://127.0.0.1:${readFileSync(port, 'utf8').split('\n')[0]}/json`)).json()).find(t => t.type === 'page');
  const ws = new WebSocket(tab.webSocketDebuggerUrl), calls = new Map(), b = { errors: [] };
  await new Promise(r => { ws.onopen = r; });
  let id = 0;
  ws.onmessage = (m) => {
    const d = JSON.parse(m.data);
    if (d.id) { calls.get(d.id)(d); calls.delete(d.id); }
    else if (d.method === 'Runtime.exceptionThrown') b.errors.push(d.params.exceptionDetails.exception?.description ?? d.params.exceptionDetails.text);
  };
  b.send = (method, params = {}) => new Promise((ok, no) => { calls.set(++id, d => d.error ? no(new Error(method + ' ' + d.error.message)) : ok(d.result)); ws.send(JSON.stringify({ id, method, params })); });
  b.js = async (expression) => { const r = await b.send('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true }); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description ?? r.exceptionDetails.text); return r.result.value; };
  b.until = async (expression, ms = 8000) => { for (const t0 = Date.now(); Date.now() - t0 < ms; await wait(40)) if (await b.js(expression)) return true; return false; };
  b.size = async (width, height, mobile) => { await b.send('Emulation.setDeviceMetricsOverride', { width, height, deviceScaleFactor: 1.5, mobile }); await b.send('Emulation.setTouchEmulationEnabled', { enabled: mobile }); };
  b.open = async (url) => { await b.send('Page.navigate', { url }); await wait(150); await b.until('document.readyState === "complete"'); };
  b.shot = async () => (await b.send('Page.captureScreenshot', { format: 'png' })).data;
  b.files = async (selector, files) => { const { result } = await b.send('Runtime.evaluate', { expression: `document.querySelector(${JSON.stringify(selector)})` }); await b.send('DOM.setFileInputFiles', { files, objectId: result.objectId }); };
  b.close = async () => { await b.send('Browser.close').catch(() => {}); await wait(500); proc.kill(); await wait(300); try { rmSync(home, { recursive: true, force: true, maxRetries: 5, retryDelay: 300 }); } catch { /* 浏览器还没放开文件，系统会自己清理 */ } };
  await Promise.all(['Runtime.enable', 'Page.enable', 'DOM.enable'].map(m => b.send(m)));
  return b;
}

// ---------- 像家长一样操作一遍 ----------
let bad = 0;
const ok = (name, pass, info = '') => { if (!pass) bad++; console.log(`${pass ? '通过' : '失败'}  ${name}${info ? '  ' + info : ''}`); };
const t = await toy(), b = await browser(), shots = [], names = () => [...t.card.keys()].sort();
const snap = async () => shots.push(await b.shot());
const click = (text, root = 'document') => b.js(`[...${root}.querySelectorAll('button')].find(b => b.offsetParent && b.textContent === ${JSON.stringify(text)}).click()`);
const settled = () => b.until(`document.getElementById('bar').hidden || !document.getElementById('ok').hidden`);
const bar = () => b.js(`document.getElementById('bar').hidden ? '' : document.getElementById('doing').textContent`);
const rows = () => b.js(`[...document.querySelectorAll('.story b')].map(b => b.textContent).join('|')`);
// 存储卡上一张图里几个点的颜色：玩具看到的，手机看到的
const colors = (path, points) => { const { w, h, dots } = split(t.card.get(path)); return points.map(([x, y]) => { const v = dots.readUInt16LE((y * w + x) * 2); return [(v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31].map(Math.round); }).concat([[w, h]]); };
const front = (path, points) => b.js(`fetch('data:image/jpeg;base64,${split(t.card.get(path)).jpeg.toString('base64')}').then(r => r.blob()).then(createImageBitmap).then(i => {
  const c = new OffscreenCanvas(i.width, i.height).getContext('2d'); c.drawImage(i, 0, 0); return ${JSON.stringify(points)}.map(([x, y]) => [...c.getImageData(x, y, 1, 1).data].slice(0, 3)).concat([[i.width, i.height]]); })`);
const near = (a, b) => a.every((v, i) => Math.abs(v - b[i]) < 40);
const loaded = (n, what = '#photos img, .story img') => `document.querySelectorAll('${what}').length === ${n} && [...document.querySelectorAll('${what}')].every(i => i.naturalWidth >= 360)`;
// 板子能不能看：前面是一张普通的 JPEG（不是渐进式），长宽是 8 的倍数，后面的点和它一样大
const size = (j) => { const i = j.indexOf(Buffer.from('ffc00011', 'hex')); return i < 0 ? [] : [j.readUInt16BE(i + 7), j.readUInt16BE(i + 5)]; };
const plain = (j) => { const { w, h, jpeg } = split(j), [W, H] = size(jpeg); return W === w && H === h && w % 8 === 0 && h % 8 === 0 ? `${w}×${h}` : '不行'; };
try {
  const dir = at('build/web/samples'), file = (name, data) => { writeFileSync(join(dir, name), data); return join(dir, name); };
  rmSync(dir, { recursive: true, force: true }); mkdirSync(dir, { recursive: true });
  await b.size(390, 844, true);

  // 口令
  await b.open(t.url);
  ok('没有口令时，先请大人输入', await b.js(`!document.getElementById('door').hidden && document.getElementById('home').hidden`));
  await snap();
  const enter = (code) => b.js(`document.getElementById('code').value = '${code}'; document.querySelector('#door button').click()`);
  ok('手机上不提拖文件', await b.js(`matchMedia('(hover: none)').matches`));
  await enter('1234');
  ok('口令不对会说', await b.until(`document.getElementById('why').textContent.includes('口令不对')`));
  await enter(t.code);
  ok('口令对了就进去，空的地方告诉大人能放什么', await b.until(`!document.getElementById('home').hidden && !document.getElementById('none1').hidden && !document.getElementById('none2').hidden`));
  await snap();

  // 准备几个文件：带封面的 mp3、立体声 wav、横着存的手机照片
  const jpeg = (w, h, paint, type = 'jpeg') => b.js(`(() => { const c = document.createElement('canvas'); c.width = ${w}; c.height = ${h}; const g = c.getContext('2d'); ${paint}; return c.toDataURL('image/${type}', 0.9).split(',')[1]; })()`).then(s => Buffer.from(s, 'base64'));
  const cover = await jpeg(500, 500, `g.fillStyle = '#2E8B57'; g.fillRect(0, 0, 500, 500)`);
  const frame = (id, data) => { const h = Buffer.alloc(10); h.write(id); h.writeUInt32BE(data.length, 4); return Buffer.concat([h, data]); };
  const tags = Buffer.concat([frame('TIT2', Buffer.from('\x03睡前故事')), frame('APIC', Buffer.concat([Buffer.from('\x01image/jpeg\0\x03'), Buffer.from('\ufeff封面\0', 'utf16le'), cover])), Buffer.alloc(200)]);
  const id3 = Buffer.concat([Buffer.from('ID3\x03\0\0'), Buffer.from([21, 14, 7, 0].map(s => tags.length >> s & 127)), tags]), sound = Buffer.concat([Buffer.alloc(33), Buffer.from('fffb9064', 'hex'), Buffer.alloc(300000, 85)]);
  const pcm = Buffer.alloc(44100 * 4), head = Buffer.from('RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0\0\0\0\0\0\0\0\0\x04\0\x10\0data\0\0\0\0', 'latin1');      // 一秒，左声道有声、右声道没有
  for (let i = 0; i < 44100; i++) pcm.writeInt16LE(Math.round(20000 * Math.sin(i * 440 * 2 * Math.PI / 44100)), i * 4);
  head.writeUInt32LE(36 + pcm.length, 4); head.writeUInt32LE(44100, 24); head.writeUInt32LE(176400, 28); head.writeUInt32LE(pcm.length, 40);
  const photo = await jpeg(1600, 1200, `g.fillStyle = '#D02020'; g.fillRect(0, 0, 800, 1200); g.fillStyle = '#2040C0'; g.fillRect(800, 0, 800, 1200)`);
  const sideways = Buffer.concat([photo.subarray(0, 2), Buffer.from('ffe1002245786966000049492a00080000000100120103000100000006000000' + '00000000', 'hex'), photo.subarray(2)]);
  const art2 = (n) => readFileSync(at('build/art', n + '.png')), sample = { mp3: file('03-睡前故事.mp3', Buffer.concat([id3, sound])), wav: file('外婆: 讲的故事.wav'.replace(':', ''), Buffer.concat([head, pcm])), photo: file('横着存的.jpg', sideways), art: ['photo_0', 'photo_1', 'photo_2'].map(n => file(n + '.png', art2(n))) };

  // 故事
  t.slow = 60;
  await b.files('#add1', [sample.mp3, sample.wav]);
  await b.until(`document.getElementById('done').value > 100`); await snap(); t.slow = 0;
  await b.until(`document.getElementById('doing').textContent.startsWith('放好了')`);
  const mp3 = t.card.get('stories/01 睡前故事.mp3'), wav = t.card.get('stories/02 外婆 讲的故事.wav');
  ok('mp3 去掉标签，声音一个字节不变，封面单独存', mp3?.equals(sound.subarray(33)) && t.card.has('stories/01 睡前故事.jpg'), names().join('、'));
  ok('别的声音转成 24 kHz 单声道 wav', wav?.readUInt32LE(24) === 24000 && wav.readUInt16LE(22) === 1 && Math.abs(wav.length - 48044) < 100 && Math.abs(Math.max(...new Int16Array(wav.buffer.slice(wav.byteOffset + 44, wav.byteOffset + 20044))) - 10000) < 800, `${wav?.length} 字节`);
  const spots = [[180, 180], [2, 2]];
  for (const [who, c] of [['玩具', colors('stories/01 睡前故事.jpg', spots)], ['手机', await front('stories/01 睡前故事.jpg', spots)]]) ok(`封面裁成 360×360 的圆，圆外是黑的，${who}上看是这样`, near(c[0], [46, 139, 87]) && near(c[1], [0, 0, 0]) && c[2].join() === '360,360', c.join(' '));
  await click('知道了');

  // 照片
  await b.files('#add2', [sample.photo, ...sample.art]); await settled();
  const shotsOnCard = names().filter(n => n.startsWith('photos/'));
  let turned = false;
  for (const n of shotsOnCard) for (const c of [colors(n, [[180, 60], [180, 300]])]) turned ||= near(c[0], [208, 32, 32]) && near(c[1], [32, 64, 192]) && c[2].join() === '360,480' && (await front(n, [[180, 60], [180, 300]])).every((v, i) => i === 2 ? v.join() === '360,480' : near(v, c[i]));
  ok('四张照片都放进去了，横着存的会自动转正', shotsOnCard.length === 4 && turned, await bar());
  const kinds = [...t.card].filter(([n]) => n.endsWith('.jpg')).map(([, j]) => plain(j));
  ok('照片和封面都是板子能看的，后面接着给玩具看的点', kinds.join('、') === '360×360、360×480、480×360、360×480、480×360', kinds.join('、') + `，最大 ${(Math.max(...shotsOnCard.map(n => t.card.get(n).length)) / 1024).toFixed(0)} KB`);
  await click('知道了');
  await b.until(loaded(5));
  await b.js(`document.querySelector('.story .row').click(); document.querySelector('#photos button').click()`); await wait(150); await snap();
  ok('小图都显示出来', await b.js(loaded(5)));
  ok('照片点一下只是选中', names().filter(n => n.startsWith('photos/')).length === 4);
  await b.js(`document.querySelector('#photos [aria-pressed=true]').click()`); await wait(60); await settled();
  ok('再点一下才删掉', names().filter(n => n.startsWith('photos/')).length === 3 && await bar() === '');

  // 改名、排顺序、删除：封面跟着走
  await click('改名'); await b.js(`document.querySelector('.name input').value = ' 月亮/上的*兔子. '`); await snap(); await click('好', `document.querySelector('.name')`); await wait(60); await settled();
  ok('改名，封面一起改，不能用的符号去掉', names().slice(-3).join('|') === 'stories/01 月亮 上的 兔子.jpg|stories/01 月亮 上的 兔子.mp3|stories/02 外婆 讲的故事.wav', names().join('、'));
  await click('往后'); await wait(60); await settled();
  ok('往后挪，封面跟着走，还停在它上面', await rows() === '外婆 讲的故事|月亮 上的 兔子' && t.card.has('stories/02 月亮 上的 兔子.jpg') && t.card.get('stories/02 月亮 上的 兔子.mp3').equals(mp3) && await b.js(`document.querySelector('.story:last-child .more') !== null`), names().join('、'));
  await b.files('#add1', [sample.mp3, sample.mp3]); await wait(60); await settled();
  ok('同名的故事不会互相盖掉', await rows() === '外婆 讲的故事|月亮 上的 兔子|睡前故事|睡前故事', await rows());
  await click('知道了'); await b.js(`document.querySelectorAll('.story .row')[3].click()`); await click('往前'); await wait(60); await settled();
  ok('同名的也能对调', await rows() === '外婆 讲的故事|月亮 上的 兔子|睡前故事|睡前故事' && names().filter(n => n.includes('睡前')).join('|') === 'stories/03 睡前故事.jpg|stories/03 睡前故事.mp3|stories/04 睡前故事.jpg|stories/04 睡前故事.mp3', names().join('、'));
  await click('删除'); const before = t.card.size; await wait(80);
  ok('删除要点两下', t.card.size === before);
  await click('确定删除'); await wait(60); await settled();
  ok('删掉故事，封面也删掉', t.card.size === before - 2 && await rows() === '外婆 讲的故事|月亮 上的 兔子|睡前故事', names().join('、'));

  // 用读卡器直接放进去的
  t.card.set('stories/3只小熊.MP3', sound); t.card.set('stories/3只小熊.JPG', t.card.get(names().find(n => n.endsWith('睡前故事.jpg'))));
  await b.open(`${t.url}?k=${t.code}`); await b.until(loaded(3, '.story img'));
  ok('读卡器放进去的也看得到，名字里的数字不当序号', await rows() === '外婆 讲的故事|月亮 上的 兔子|睡前故事|3只小熊', await rows());
  await b.js(`document.querySelectorAll('.story .row')[3].click()`); await click('往前'); await wait(60); await settled();
  ok('它们也能排顺序', await rows() === '外婆 讲的故事|月亮 上的 兔子|3只小熊|睡前故事' && t.card.has('stories/03 3只小熊.MP3') && t.card.has('stories/03 3只小熊.jpg'), names().join('、'));
  await click('删除'); await click('确定删除'); await wait(60); await settled();

  // 出错时
  await b.files('#add1', [file('坏的.m4a', Buffer.alloc(5000, 7)), file('录像.mp4', Buffer.alloc(100))]); await wait(60); await settled();
  ok('打不开的声音和视频，说清楚是哪个', (await bar()).includes('坏的.m4a') && (await bar()).includes('视频现在还放不了'), await bar());
  t.free = 1.5e6; await b.js(`document.getElementById('ok').click()`); await b.files('#add1', [sample.wav]); await wait(60); await settled();      // 上一次刷新时还以为有空间
  await b.files('#add1', [sample.wav]); await wait(60); await settled();
  ok('存储卡满了会说', (await bar()).includes('存储卡满了'), await bar());
  t.free = 29.8e9; t.code = '5555'; await b.files('#add2', [sample.art[0]]); await wait(60); await settled();
  ok('玩具换了口令，请大人重新输入', await b.js(`!document.getElementById('door').hidden && document.getElementById('home').hidden`), await bar());
  await enter('5555'); await b.until(`!document.getElementById('home').hidden`);

  // 电脑上：拖进来
  await b.size(1280, 800, false); await b.open(`${t.url}?k=5555`); await b.until(loaded(3, '#photos img'));
  await b.js(`(async () => { const d = new DataTransfer(); d.items.add(new File([await (await fetch('/api/file?k=5555&path=' + encodeURIComponent('stories/02 月亮 上的 兔子.jpg'))).blob()], '拖进来的.png', { type: 'image/png' })); dispatchEvent(new DragEvent('drop', { dataTransfer: d, cancelable: true })); })()`); await wait(100); await settled();
  ok('在电脑上拖进来也能放', names().filter(n => n.startsWith('photos/')).length === 4, await bar());
  await b.js(`document.querySelectorAll('.story .row')[1].click()`); await wait(150);
  const desk = await b.shot();
  ok('电脑上不会左右晃', await b.js(`document.documentElement.scrollWidth <= innerWidth`));
  for (const w of [360, 320]) {
    await b.size(w, 640, true); await wait(150);
    ok(`${w} 像素宽的手机上不会左右晃，按钮都够大`, await b.js(`document.documentElement.scrollWidth <= innerWidth && [...document.querySelectorAll('button, .pick')].filter(e => e.offsetParent).every(e => e.offsetHeight >= 44 && e.offsetWidth >= 44)`));
  }

  // 整张都要留着，四个角一个也不能少；颜色变化的地方不能糊；透明的地方变成白的
  const put = async (name, data) => { const had = new Set(names()); await b.files('#add2', [file(name, data)]); await wait(60); await settled(); return names().find(n => !had.has(n)); };
  const corner = (w, h) => `g.fillStyle = '#808080'; g.fillRect(0, 0, ${w}, ${h}); ['#E02020', '#20A040', '#2040E0', '#E0D020'].forEach((c, i) => { const s = Math.min(${w}, ${h}) / 9; g.fillStyle = c; g.fillRect(i % 2 ? ${w} - s : 0, i > 1 ? ${h} - s : 0, s, s); })`, CORNERS = [[224, 32, 32], [32, 160, 64], [32, 64, 224], [224, 208, 32]];
  let lost = '';
  for (const [w, h, size] of [[1600, 1200, '480×360'], [1179, 2556, '360×784'], [900, 900, '360×360'], [3000, 600, '1080×216'], [200, 150, '480×360']]) {
    const n = await put(`${w}.jpg`, await jpeg(w, h, corner(w, h))), got = plain(t.card.get(n)), [W, H] = got.split('×').map(Number), c = await colors(n, [[9, 9], [W - 10, 9], [9, H - 10], [W - 10, H - 10]]);
    if (got !== size || !CORNERS.every((v, i) => near(c[i], v))) lost += ` ${w}×${h} → ${got}`;
  }
  ok('照片不裁剪，四个角都在；特别长的缩到玩具放得下', !lost, lost);
  const edge = await colors(await put('红和绿.png', await jpeg(720, 720, `g.fillStyle = '#E02020'; g.fillRect(0, 0, 361, 720); g.fillStyle = '#20A040'; g.fillRect(361, 0, 359, 720)`, 'png')), [[178, 100], [179, 100], [181, 100], [182, 100]]);
  ok('红花绿叶的边上，颜色不糊', near(edge[0], CORNERS[0]) && near(edge[1], CORNERS[0]) && near(edge[2], CORNERS[1]) && near(edge[3], CORNERS[1]), edge.slice(0, 4).join(' '));
  const clear = await colors(await put('贴纸.png', await jpeg(500, 500, `g.fillStyle = '#2040E0'; g.fillRect(200, 200, 100, 100)`, 'png')), [[20, 20], [180, 180]]);
  ok('透明的地方是白的', near(clear[0], [255, 255, 255]) && near(clear[1], CORNERS[2]));

  // 换成屏幕的颜色时，花纹要和玩具自己换的一样，见 ui/photo.c
  const grain = readFileSync(at('ui/photo.c'), 'utf8').match(/PATTERN\[64\] = \{([^}]*)/)[1].split(',').map(Number), flat = split(t.card.get(await put('一种颜色.png', await jpeg(400, 400, `g.fillStyle = 'rgb(200,101,77)'; g.fillRect(0, 0, 400, 400)`, 'png'))));
  const want = (x, y) => { const extra = (grain[y % 8 * 8 + x % 8] * 2 + 1) * 255, c = (v, k) => Math.floor((v * k + extra) / 32640); return c(200, 3968) << 11 | c(101, 8064) << 5 | c(77, 3968); };
  let odd = 0;
  for (let i = 0; i < 360 * 360; i++) if (flat.dots.readUInt16LE(i * 2) !== want(i % 360, Math.floor(i / 360))) odd++;
  ok('颜色按屏幕换好，和玩具自己换的一个点也不差', odd === 0, `${odd} 个点不一样`);

  // 手机拍的大照片（3024×4032），画满细条纹，缩小以后每个屏幕点 0.35 条。浏览器自己一步缩小只剩一半多，会发糊
  const fine = 2 * Math.PI * 0.35, stripes = await jpeg(3024, 4032, `for (let x = 0; x < 3024; x++) { const v = Math.round(128 + 100 * Math.sin(${fine} * x * 360 / 3024)); g.fillStyle = \`rgb(\${v},\${v},\${v})\`; g.fillRect(x, 0, 1, 4032); }`);
  const row = await colors(await put('大照片.jpg', stripes), Array.from({ length: 200 }, (_, i) => [80 + i, 180]));
  const wave = row.slice(0, 200).reduce(([c, s], [v], i) => [c + (v - 128) * Math.cos(fine * i), s + (v - 128) * Math.sin(fine * i)], [0, 0]), left = Math.hypot(...wave) / 100 / 100;
  ok('手机拍的大照片缩小以后，细的地方还清楚，也没有锐化过头', left > 0.95 && left < 1.3, `细条纹留下 ${(left * 100).toFixed(0)}%`);

  t.server.closeAllConnections(); await new Promise(r => t.server.close(r));
  await b.files('#add2', [sample.art[0]]); await wait(60); await settled();
  ok('玩具关掉了，请大人回去看看', (await bar()).includes('断开了'), await bar());
  ok('网页没有报错', b.errors.length === 0, b.errors.join('；'));

  // 几张手机截图拼成一张
  mkdirSync(at('build/shots'), { recursive: true });
  writeFileSync(at('build/shots/6-transfer-pc.png'), Buffer.from(desk, 'base64'));
  await b.send('Emulation.setDeviceMetricsOverride', { width: 16 + 406 * shots.length, height: 876, deviceScaleFactor: 1, mobile: false });
  await b.open('about:blank');
  await b.js(`document.body.style = 'margin:16px;display:flex;gap:16px;background:#999'; Promise.all(${JSON.stringify(shots)}.map(s => { const i = new Image(390, 844); i.src = 'data:image/png;base64,' + s; document.body.append(i); return i.decode(); }))`);
  writeFileSync(at('build/shots/6-transfer-phone.png'), Buffer.from(await b.shot(), 'base64'));
} finally { await b.close(); t.server.close(); }
console.log(bad ? `\n${bad} 项没通过` : '\n全部通过。截图是 build/shots/6-transfer-*.png，改完网页一定要打开看。');
process.exit(bad ? 1 : 0);
