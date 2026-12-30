// 在 Node 里运行同一份界面，给自动检查用
import { readFileSync, writeFileSync } from 'node:fs';
import { deflateSync, crc32 } from 'node:zlib';

const root = new URL('../', import.meta.url);
export async function boot(seed = 7) {
  const log = [];
  let ex;
  const str = (p) => { const m = new Uint8Array(ex.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
  const env = { say: (p) => log.push(['say', str(p)]), sfx: (i) => log.push(['sfx', i]), talk: () => log.push(['talk']), hang_up: () => log.push(['hang_up']), log: (p) => log.push(['log', str(p).trim()]), setting: (i, v) => log.push(['setting', i, v]), rest: (s) => log.push(['rest', s]), event: (p, v) => log.push([str(p), v]) };
  const wasi = new Proxy({}, { get: (_, k) => (...a) => { if (k === 'proc_exit') throw new Error('界面程序中止 ' + a[0]); return 0; } });
  ({ instance: { exports: ex } } = await WebAssembly.instantiate(readFileSync(new URL('build/ui.wasm', root)), { env, wasi_snapshot_preview1: wasi }));
  ex._initialize?.();
  const put = (data) => { const p = ex.ui_alloc(data.length); new Uint8Array(ex.memory.buffer).set(data, p); return p; };
  ex.ui_boot(put(readFileSync(new URL('build/art.bin', root))), put(readFileSync(new URL('build/font.bin', root))), seed);
  const line = ex.ui_alloc(1024), pass = (s) => { new Uint8Array(ex.memory.buffer).set(new TextEncoder().encode(s + '\0'), line); return line; };

  const ui = {
    ex, log, said: () => log.filter(l => l[0] === 'say').map(l => l[1]),
    app: () => str(ex.ui_current()), texts: () => str(ex.ui_texts()),
    heard: (s) => ex.ui_heard(pass(s)), says: (s) => ex.ui_says(pass(s)),
    run(ms) { const px = []; for (let t = 0; t < ms; t += 33) px.push(ex.ui_step(33)); return px; },
    skip(s) { let px = 0; for (let t = 0; t < s; t++) px += ex.ui_step(1000); return px; },      // 快进几秒，画面只画最后的样子
    tap(x, y, ms = 60) { ex.ui_touch(x, y, 1); this.run(ms); ex.ui_touch(x, y, 0); this.run(66); },
    swipe(dx, y = 180, ms = 160) { const n = Math.ceil(ms / 33), x0 = 180 - dx / 2; for (let i = 0; i <= n; i++) { ex.ui_touch(Math.round(x0 + dx * i / n), y, 1); this.run(33); } ex.ui_touch(x0 + dx, y, 0); this.run(500); },
    rgb() {
      const f = new Uint16Array(ex.memory.buffer, ex.ui_fb(), 360 * 360), out = Buffer.alloc(360 * 360 * 3);
      for (let i = 0; i < f.length; i++) {
        const v = f[i], x = i % 360 - 179.5, y = (i / 360 | 0) - 179.5, inside = x * x + y * y < 180 * 180;
        out[i * 3] = inside ? (v >> 11) * 255 / 31 : 232; out[i * 3 + 1] = inside ? ((v >> 5) & 63) * 255 / 63 : 236; out[i * 3 + 2] = inside ? (v & 31) * 255 / 31 : 240;
      }
      return out;
    },
  };
  return ui;
}

export function png(file, w, h, rgb) {
  const raw = Buffer.alloc(h * (w * 3 + 1));
  for (let y = 0; y < h; y++) rgb.copy(raw, y * (w * 3 + 1) + 1, y * w * 3, (y + 1) * w * 3);
  const chunk = (t, d) => { const b = Buffer.concat([Buffer.from(t), d]), o = Buffer.alloc(b.length + 8); o.writeUInt32BE(d.length, 0); b.copy(o, 4); o.writeUInt32BE(crc32(b), b.length + 4); return o; };
  const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(w, 0); ihdr.writeUInt32BE(h, 4); ihdr[8] = 8; ihdr[9] = 2;
  writeFileSync(file, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ihdr), chunk('IDAT', deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
}

// 多张截图拼成一张，AI 看一眼就能检查全部画面
export function sheet(file, shots, cols = 5) {
  const S = 360, rows = Math.ceil(shots.length / cols), W = cols * S, H = rows * S, out = Buffer.alloc(W * H * 3, 235);
  shots.forEach((s, i) => { for (let y = 0; y < S; y++) s.copy(out, (((i / cols | 0) * S + y) * W + (i % cols) * S) * 3, y * S * 3, (y + 1) * S * 3); });
  png(file, W, H, out);
}
