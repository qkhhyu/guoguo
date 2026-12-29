// 快速查错：只对我们自己的固件文件做语法检查，不必等整个固件编译。要求已经配置过一次（build/compile_commands.json）。
import { readFileSync, existsSync } from 'node:fs';
import { spawn } from 'node:child_process';
import { freemem } from 'node:os';
import { join, dirname, basename } from 'node:path';
import { fileURLToPath } from 'node:url';

const xz = join(dirname(fileURLToPath(import.meta.url)), '../.deps/xiaozhi'), db = join(xz, 'build/compile_commands.json');
if (!existsSync(db)) { console.error('先运行一次 node tools/firmware.mjs'); process.exit(1); }
// Windows 命令行拆分：\" 是字面引号，单独的 " 只用来包住空格
function split(line) {
  const out = []; let cur = '', quoted = false;
  for (let i = 0; i < line.length; i++) {
    const ch = line[i];
    if (ch === '\\' && line[i + 1] === '"') { cur += '"'; i++; }
    else if (ch === '"') quoted = !quoted;
    else if (ch === ' ' && !quoted) { if (cur) out.push(cur); cur = ''; }
    else cur += ch;
  }
  if (cur) out.push(cur);
  return out;
}
const only = process.argv.slice(2);
const jobs = JSON.parse(readFileSync(db, 'utf8')).filter(c => c.file.replace(/\\/g, '/').includes('/boards/guoguo/') && (only.length ? only.includes(basename(c.file)) : !/^font_/.test(basename(c.file))));
jobs.sort((a, b) => b.file.endsWith('.cc') - a.file.endsWith('.cc'));      // C++ 慢，先做
let bad = 0;
const check = (c) => new Promise(done => {
  const args = split(c.command), exe = args.shift(), o = args.indexOf('-o');
  if (o >= 0) args.splice(o, 2);
  let out = '';
  const p = spawn(exe, [...args.filter(a => a !== '-c'), '-fsyntax-only'], { cwd: c.directory, stdio: ['ignore', 'ignore', 'pipe'] });
  p.stderr.on('data', d => { out += d; });
  p.on('error', e => { out += e.message + ' error'; });
  p.on('close', code => {
    if (code !== 0) bad++;
    console.log([`${code === 0 ? '通过' : '失败'}  ${basename(c.file)}`, ...out.split('\n').filter(l => /error|warning|note:/.test(l)).slice(0, 14)].join('\n'));
    done();
  });
});
// 一个 C++ 编译进程要几百 MB，内存宽裕才多开
await Promise.all(Array.from({ length: freemem() > 8 * 1024 ** 3 ? 5 : 2 }, async () => { for (let c; (c = jobs.shift());) await check(c); }));
process.exit(bad ? 1 : 0);
