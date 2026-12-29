// 只把界面里真正显示的字做进字库。文字从 ui/*.c 的字符串里自动收集，改了文案不用动这里。
// 字体：昭源环方 Chiron GoRound TC，SIL OFL 1.1，可商用。
import { mkdirSync, readFileSync, readdirSync, writeFileSync, existsSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const root = new URL('../', import.meta.url), p = (f) => fileURLToPath(new URL(f, root));
const src = readFileSync(p('ui/app_parent.c'), 'utf8').replace(/\/\*[\s\S]*?\*\//g, '');
const chars = [...new Set([...src.matchAll(/"((?:[^"\\]|\\.)*)"/g)].flatMap(m => [...m[1]]).filter(c => c > '\u007f'))].sort().join('');
mkdirSync(p('build/fonts'), { recursive: true });
const ascii = Array.from({ length: 95 }, (_, i) => String.fromCharCode(32 + i)).join('');
const stamp = p('build/fonts/chars.txt'), key = chars + '|v3';
if (existsSync(stamp) && readFileSync(stamp, 'utf8') === key) process.exit(0);
const run = (cmd, args) => { const r = spawnSync(cmd, args, { stdio: 'inherit' }); if (r.status !== 0) { console.error(`生成字库失败：${cmd}`); process.exit(1); } };
writeFileSync(p('build/fonts/need.txt'), chars + ascii);
run('python', ['-X', 'utf8', p('tools/fontprep.py'), p('.deps/fonts/ChironGoRoundTC.ttf'), p('build/fonts/subset.ttf'), '600', p('build/fonts/need.txt')]);
for (const [name, size, pick] of [['font_cn_20', 20, ['-r', '0x20-0x7E', '--symbols', chars]], ['font_cn_26', 26, ['-r', '0x20-0x7E', '--symbols', chars]], ['font_num_64', 64, ['--symbols', '0123456789:×']]])
  run(process.execPath, [p('.deps/node/node_modules/lv_font_conv/lv_font_conv.js'), '--bpp', '4', '--size', String(size), '--font', p('build/fonts/subset.ttf'),
    ...pick, '--format', 'lvgl', '--lv-include', 'lvgl.h', '--no-compress', '-o', p(`build/fonts/${name}.c`)]);
writeFileSync(stamp, key);
console.log(`字库 ${chars.length} 个汉字和标点`);
