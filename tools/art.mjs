// SVG -> RGB565 图包 build/art.bin，并生成编号头文件 ui/art_ids.h。网页预览和板子用同一个图包。
//   "ART2" u32 数量；每张 {u16 宽, u16 高, u8 带透明, u8 压缩过, u16 空, u32 偏移, u32 字节数}；数据按 16 字节对齐
// 大图用 LZ4 压缩，用到时由 ui/art.c 解开；小图不压缩，直接从 Flash 里画
import { writeFileSync, mkdirSync, readFileSync, existsSync } from 'node:fs';
import { createRequire } from 'node:module';
import { UI_ART } from '../art/ui_art.mjs';
import { BUILTIN_ART } from '../art/builtin.mjs';
import { lz4 } from './lz4.mjs';

const root = new URL('../', import.meta.url);
const { Resvg } = createRequire(new URL('.deps/node/package.json', root))('@resvg/resvg-js');
const list = [...UI_ART, ...BUILTIN_ART], PARTITION = 2 * 1048576;
mkdirSync(new URL('build/', root), { recursive: true });

// 8×8 有序抖动：RGB565 颜色少，渐变不抖动会出现一圈圈色带
const B = [0, 32, 8, 40, 2, 34, 10, 42, 48, 16, 56, 24, 50, 18, 58, 26, 12, 44, 4, 36, 14, 46, 6, 38, 60, 28, 52, 20, 62, 30, 54, 22,
  3, 35, 11, 43, 1, 33, 9, 41, 51, 19, 59, 27, 49, 17, 57, 25, 15, 47, 7, 39, 13, 45, 5, 37, 63, 31, 55, 23, 61, 29, 53, 21];
const q = (v, step, t, max) => Math.min(max, Math.floor(v / step + t));

const images = [], sheet = [];
for (const [name, w, h, alpha, body] of list) {
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">${body}</svg>`;
  const img = new Resvg(svg, { font: { loadSystemFonts: false } }).render(), px = img.pixels; // 预乘 RGBA
  if (img.width !== w || img.height !== h) throw new Error(`${name}: 尺寸不符 ${img.width}×${img.height}`);
  const out = Buffer.alloc(w * h * (alpha ? 3 : 2));
  // 整屏图一律裁成圆，圆外涂黑：横滑时看到的是圆东西滚过去，不是方图片
  const disc = !alpha && w === 360 && h === 360;
  for (let i = 0; i < w * h; i++) {
    const a = px[i * 4 + 3], t = (B[(((i / w) | 0) & 7) * 8 + ((i % w) & 7)] + 0.5) / 64;
    const un = (c) => a ? Math.min(255, c * 255 / a) : 0;
    const edge = disc ? Math.max(0, Math.min(1, 180.5 - Math.hypot(i % w - 179.5, (i / w | 0) - 179.5))) : 1;
    const r = q(edge * un(px[i * 4]), 255 / 31, t, 31), g = q(edge * un(px[i * 4 + 1]), 255 / 63, t, 63), b = q(edge * un(px[i * 4 + 2]), 255 / 31, t, 31);
    out.writeUInt16LE((r << 11) | (g << 5) | b, i * 2);
    if (alpha) out[w * h * 2 + i] = a;
    else if (disc) { /* 圆外已涂黑 */ }
    else if (a !== 255) throw new Error(`${name}: 标为不透明，但有透明像素`);
  }
  images.push({ name, w, h, alpha, out });
  sheet.push([name, img.asPng()]);
}

const align = (n) => (n + 15) & ~15;
let off = align(8 + images.length * 16), raw = 0;
const head = Buffer.alloc(off), parts = [head];
head.write('ART2', 0); head.writeUInt32LE(images.length, 4);
images.forEach((m, i) => {
  const p = 8 + i * 16, packed = m.out.length > 16384, data = packed ? lz4(m.out) : m.out, pad = align(data.length) - data.length;
  head.writeUInt16LE(m.w, p); head.writeUInt16LE(m.h, p + 2); head[p + 4] = m.alpha; head[p + 5] = +packed;
  head.writeUInt32LE(off, p + 8); head.writeUInt32LE(data.length, p + 12);
  parts.push(data, Buffer.alloc(pad)); off += data.length + pad; raw += m.out.length;
});
if (off > PARTITION) throw new Error(`图包 ${(off / 1048576).toFixed(2)} MB，超过板子上 ${PARTITION / 1048576} MB 的分区，要删图，或者改 firmware/board/partitions.csv`);
writeFileSync(new URL('build/art.bin', root), Buffer.concat(parts));

const ids = `/* 由 tools/art.mjs 生成，不要手改 */\n#pragma once\ntypedef enum {\n${images.map(m => `    ART_${m.name.toUpperCase()},`).join('\n')}\n    ART_COUNT\n} art_id_t;\n`;
const idFile = new URL('ui/art_ids.h', root);
if (!existsSync(idFile) || readFileSync(idFile, 'utf8') !== ids) writeFileSync(idFile, ids);

if (process.argv.includes('--png')) {
  mkdirSync(new URL('build/art/', root), { recursive: true });
  for (const [n, png] of sheet) writeFileSync(new URL(`build/art/${n}.png`, root), png);
}
console.log(`图包 ${images.length} 张，${(raw / 1048576).toFixed(2)} MB 压成 ${(off / 1048576).toFixed(2)} MB，占分区 ${(off / PARTITION * 100).toFixed(0)}%`);
