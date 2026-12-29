// 做字库。字体：昭源环方 Chiron GoRound TC，SIL OFL 1.1，可商用。
// 1. 家长设置：只做真正显示的字，从 ui/app_parent.c 的字符串里自动收集，改了文案不用动这里
// 2. 聊天时的文字：孩子和小智什么都可能说，所以常用字都做进去，放在 build/font.bin。格式见 ui/font.c
import { mkdirSync, readFileSync, writeFileSync, existsSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';

const root = new URL('../', import.meta.url), p = (f) => fileURLToPath(new URL(f, root));
const src = readFileSync(p('ui/app_parent.c'), 'utf8').replace(/\/\*[\s\S]*?\*\//g, '');
const chars = [...new Set([...src.matchAll(/"((?:[^"\\]|\\.)*)"/g)].flatMap(m => [...m[1]]).filter(c => c > '\u007f'))].sort().join('');
mkdirSync(p('build/fonts'), { recursive: true });
const ascii = Array.from({ length: 95 }, (_, i) => String.fromCharCode(32 + i)).join('');
const run = (cmd, args) => { const r = spawnSync(cmd, args, { stdio: 'inherit' }); if (r.status !== 0) { console.error(`生成字库失败：${cmd}`); process.exit(1); } };
const subset = (name, text) => { writeFileSync(p(`build/fonts/${name}.txt`), text); run('python', ['-X', 'utf8', p('tools/fontprep.py'), p('.deps/fonts/ChironGoRoundTC.ttf'), p(`build/fonts/${name}.ttf`), '600', p(`build/fonts/${name}.txt`)]); };
// 字没变就不重做
const once = async (name, key, make) => { const f = p(`build/fonts/${name}.stamp`); if (existsSync(f) && readFileSync(f, 'utf8') === key) return; await make(); writeFileSync(f, key); };

await once('parent', chars + '|v4', () => {
  subset('parent', chars + ascii);
  for (const [name, size, pick] of [['font_cn_20', 20, ['-r', '0x20-0x7E', '--symbols', chars]], ['font_cn_26', 26, ['-r', '0x20-0x7E', '--symbols', chars]], ['font_num_64', 64, ['--symbols', '0123456789:×']]])
    run(process.execPath, [p('.deps/node/node_modules/lv_font_conv/lv_font_conv.js'), '--bpp', '4', '--size', String(size), '--font', p('build/fonts/parent.ttf'),
      ...pick, '--format', 'lvgl', '--lv-include', 'lvgl.h', '--no-compress', '-o', p(`build/fonts/${name}.c`)]);
  console.log(`家长设置的字库 ${chars.length} 个汉字和标点`);
});

// GB2312 的 6763 个汉字，加上它没有、但名字和口语里常见的
const SIZE = 20, gbk = new TextDecoder('gbk'), han = [...'啰玥祎珺璟喆垚堃昇旸琤翀赟嘚嘢囧槑嗞彧旻晞瑀瑄'];
for (let a = 0xb0; a < 0xf8; a++) for (let b = 0xa1; b < 0xff; b++) { const c = gbk.decode(Uint8Array.of(a, b)); if (c >= '\u4e00' && c <= '\u9fff') han.push(c); }
const most = ascii + han.join('') + '、。，！？；：“”‘’（）《》〈〉【】「」『』—…·～￥％＋－×÷＝／℃°〇①②③④⑤⑥⑦⑧⑨⑩♪★☆♥';
// 这个字体的标点按港台习惯放在字中间，挪到大陆习惯的左下角：[离左边多远, 离基线多高]，null 是不动
const SPOT = { '，': [2, -3], '。': [2, -1], '、': [2, -1], '；': [4, null], '：': [4, null], '！': [5, null], '？': [3, null] };
// 预览网页只带用得到的字，不然太大
const demo = new Set([...ascii, ...['sim/page.html', 'ui/bubble.c', 'ui/app_home.c', 'ui/core.c'].flatMap(f => [...readFileSync(p(f), 'utf8')])]);
await once('talk-ttf', most, () => subset('talk', most));
await once('talk', most + SIZE + [...demo].sort().join('') + '|v3', async () => {
  const file = p('build/fonts/talk.ttf'), collect = createRequire(import.meta.url)(p('.deps/node/node_modules/lv_font_conv/lib/collect_font_data.js'));
  const font = await collect({ font: [{ source_path: file, source_bin: readFileSync(file), ranges: [{ symbols: most }] }], size: SIZE, bpp: 2, no_kerning: true });
  const pack = (glyphs) => {
    const n = glyphs.length, head = Buffer.alloc(8 + n * 10), bits = [];
    head.write('FNT1'); head.writeUInt16LE(n, 4); head[6] = font.ascent - font.descent; head[7] = -font.descent;
    let at = 0;
    glyphs.forEach(({ code, advanceWidth, bbox, pixels }, i) => {
      const px = pixels.flat(), bytes = Buffer.alloc(Math.ceil(px.length / 4)), g = 8 + n * 2 + i * 8;
      px.forEach((v, k) => { bytes[k >> 2] |= Math.round(v / 85) << 6 - k % 4 * 2; });
      head.writeUInt16LE(code, 8 + i * 2);
      head[g] = Math.round(advanceWidth); head[g + 1] = bbox.width; head[g + 2] = bbox.height; const [x, y] = SPOT[String.fromCodePoint(code)] ?? []; head.writeInt8(x ?? bbox.x, g + 3); head.writeInt8(y ?? bbox.y, g + 4); head.writeUIntLE(at, g + 5, 3);
      bits.push(bytes); at += bytes.length;
    });
    return Buffer.concat([head, ...bits]);
  };
  const all = pack(font.glyphs), some = pack(font.glyphs.filter(g => demo.has(String.fromCodePoint(g.code))));
  if (all.length > 1048576) throw new Error(`聊天的字库 ${(all.length / 1048576).toFixed(2)} MB，超过板子上 1 MB 的分区，要减字，或者改 firmware/board/partitions.csv`);
  writeFileSync(p('build/font.bin'), all);
  writeFileSync(p('build/font-demo.bin'), some);
  const lost = [...most].filter(c => !font.glyphs.some(g => g.code === c.codePointAt(0)));
  console.log(`聊天的字库 ${font.glyphs.length} 个字，${(all.length / 1048576).toFixed(2)} MB${lost.length ? '，字体里没有：' + lost.join('') : ''}；预览用 ${(some.length / 1024).toFixed(0)} KB`);
});
