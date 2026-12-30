// 一条命令构建预览：node tools/build.mjs
// 依赖都在 .deps/ 里，缺了会提示怎么装。只重新编译改动过的文件。
import { existsSync, mkdirSync, readFileSync, readdirSync, statSync, writeFileSync } from 'node:fs';
import { spawn, spawnSync } from 'node:child_process';
import { freemem } from 'node:os';
import { deflateRawSync } from 'node:zlib';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const at = (...p) => join(root, ...p);
const LV = at('.deps/lvgl'), ZIG = at('.deps/zig/ziglang', process.platform === 'win32' ? 'zig.exe' : 'zig');
for (const [p, hint] of [[ZIG, '安装编译器'], [join(LV, 'lvgl.h'), '下载 LVGL 9.5.0'], [at('.deps/node/node_modules/@resvg'), '安装画图工具']])
  if (!existsSync(p)) { console.error(`缺少依赖（${hint}）：${p}\n请先运行 bash tools/setup.sh`); process.exit(1); }

const env = { ...process.env, ZIG_GLOBAL_CACHE_DIR: at('.deps/zig-cache'), ZIG_LOCAL_CACHE_DIR: at('.deps/zig-cache') };
const run = (cmd, args) => { const r = spawnSync(cmd, args, { cwd: root, env, stdio: 'inherit' }); if (r.status) process.exit(r.status || 1); };
const mtime = (p) => existsSync(p) ? statSync(p).mtimeMs : 0;
const walk = (d, ext) => readdirSync(d, { withFileTypes: true }).flatMap(e => e.isDirectory() ? walk(join(d, e.name), ext) : e.name.endsWith(ext) ? [join(d, e.name)] : []);

run(process.execPath, [at('tools/art.mjs'), '--png']);
run(process.execPath, [at('tools/fonts.mjs')]);

const own = [...walk(at('ui'), '.c'), ...walk(at('build/fonts'), '.c'), at('sim/main.c')];
// 只编译用得到的 LVGL 源码。链接时报 undefined symbol，就在这里补上对应目录。
const USED = /^(lv_init\.c|core\/|display\/|indev\/|layouts\/|misc\/|tick\/|themes\/lv_theme\.c|osal\/lv_os(_none)?\.c|stdlib\/(lv_mem\.c|builtin\/|clib\/)|libs\/bin_decoder\/|draw\/[^/]+\.c|draw\/(sw|convert)\/(?!.*(arm2d|helium|neon|riscv))|font\/(?!.*(montserrat_(?!14\.)|cjk|unscii|dejavu))|widgets\/(arc|image|label|line)\/)/;
const lvgl = walk(join(LV, 'src'), '.c').filter(f => USED.test(f.slice(join(LV, 'src').length + 1).replace(/\\/g, '/')));
const conf = mtime(at('sim/lv_conf.h')), headers = Math.max(conf, ...walk(at('ui'), '.h').map(mtime));
const flags = ['cc', '-target', 'wasm32-wasi', '-O2', '-DLV_CONF_INCLUDE_SIMPLE', `-I${at('sim')}`, `-I${LV}`];
const jobs = [];
const objs = [...lvgl.map(f => [f, false]), ...own.map(f => [f, true])].map(([src, mine]) => {
  const obj = at('build/obj', src.slice(root.length + 1).replace(/[\\/:]/g, '_') + '.o');
  if (mtime(obj) < Math.max(mtime(src), mine ? headers : conf))
    jobs.push([src, [...flags, ...(mine ? ['-Wall', '-Wextra', '-Werror=implicit-function-declaration'] : ['-w']), '-c', src, '-o', obj]]);
  return obj;
});
mkdirSync(at('build/obj'), { recursive: true });

// 每个编译进程要占几百 MB，默认只开 2 个；内存宽裕时可用 JOBS=6 加快
const width = Number(process.env.JOBS) || (freemem() > 10 * 1024 ** 3 ? 6 : 2);
let failed = 0, done = 0;
const compile = ([src, args], tries = 0) => new Promise(res => {
  const again = () => setTimeout(() => res(compile([src, args], tries + 1)), 400 * (tries + 1));
  let p, out = '';
  try { p = spawn(ZIG, args, { env, stdio: ['ignore', 'ignore', 'pipe'] }); }
  catch (e) { if (tries < 8) return again(); throw new Error('内存不足，编译进程启动不了，请关掉一些程序再试', { cause: e }); }
  p.stderr.on('data', d => out += d);
  p.on('close', code => {
    // 内存紧张或同时抢缓存时，zig 会只报 Unexpected 或直接退出，重试即可；真正的编译错误照常失败
    if (code && ['', 'error: Unexpected'].includes(out.trim()) && tries < 8) return again();
    if (out.trim()) console.error(out.trim());
    if (code) { failed = 1; console.error(`编译失败：${src}`); }
    done++; res();
  });
});
const worker = async () => { for (let j; !failed && (j = jobs.shift());) await compile(j); };
const t0 = Date.now(), total = jobs.length;
if (jobs.length) await compile(jobs.shift());      // 先单独编一个，把缓存建好
await Promise.all(Array.from({ length: width }, worker));
if (failed) process.exit(1);
if (total) console.log(`编译 ${done} 个文件，${((Date.now() - t0) / 1000).toFixed(1)} 秒`);

const rsp = at('build/link.rsp');
writeFileSync(rsp, objs.map(o => `"${o.replace(/\\/g, '/')}"`).join('\n'));
run(ZIG, ['cc', '-target', 'wasm32-wasi', '-O2', '-mexec-model=reactor', '-Wl,-z,stack-size=262144', '-s', `@${rsp}`, '-o', at('build/ui.wasm')]);

// 打包成一个可双击打开的网页
if (existsSync(at('sim/page.html'))) {
  const b64 = (f) => deflateRawSync(readFileSync(at(f)), { level: 9 }).toString('base64');
  const html = readFileSync(at('sim/page.html'), 'utf8').replace('/*WASM*/', () => b64('build/ui.wasm')).replace('/*ART*/', () => b64('build/art.bin')).replace('/*FONT*/', () => b64('build/font-demo.bin'));
  writeFileSync(at('prototype.html'), html);
  console.log(`prototype.html ${(html.length / 1048576).toFixed(2)} MB`);
}
