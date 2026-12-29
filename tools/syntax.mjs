// 快速查错：只对我们自己的固件文件做语法检查，不必等整个固件编译。要求已经配置过一次（build/compile_commands.json）。
import { readFileSync, existsSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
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
const mine = JSON.parse(readFileSync(db, 'utf8')).filter(c => c.file.replace(/\\/g, '/').includes('/boards/guoguo/'));
const only = process.argv.slice(2);
let bad = 0;
for (const c of mine) {
  const name = basename(c.file);
  if (only.length ? !only.includes(name) : /^font_/.test(name)) continue;
  const args = split(c.command);
  const exe = args.shift(), o = args.indexOf('-o');
  if (o >= 0) args.splice(o, 2);
  const r = spawnSync(exe, [...args.filter(a => a !== '-c'), '-fsyntax-only'], { cwd: c.directory, encoding: 'utf8' });
  const out = (r.stderr || r.error?.message || '').trim();
  console.log(`${r.status === 0 ? '通过' : '失败'}  ${name}`);
  if (out) console.log(out.split('\n').filter(l => /error|warning|note:/.test(l)).slice(0, 14).join('\n'));
  if (r.status !== 0) bad++;
}
process.exit(bad ? 1 : 0);
