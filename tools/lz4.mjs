// LZ4 块格式。压缩在电脑上做，解压在 ui/art.c。没有用现成的库，是因为 Node 自带的只有 deflate，板子解起来慢好几倍。
export function lz4(src, depth = 96) {
  const n = src.length, head = new Int32Array(1 << 16).fill(-1), prev = new Int32Array(n), out = [];
  const hash = (i) => Math.imul(src[i] | src[i + 1] << 8 | src[i + 2] << 16 | src[i + 3] << 24, 2654435761) >>> 16;
  const lastMatch = n - 12, matchEnd = n - 5;      // 格式规定：最后 5 字节只能原样存
  let seen = 0;
  const find = (i) => {      // 在前面 64 KB 里找最长的相同片段
    for (; seen < i; seen++) { const h = hash(seen); prev[seen] = head[h]; head[h] = seen; }
    let best = 0, off = 0;
    if (i > lastMatch) return [0, 0];
    for (let c = head[hash(i)], d = depth; c >= 0 && i - c < 65536 && d-- > 0; c = prev[c]) {
      if (src[c + best] !== src[i + best]) continue;
      let l = 0;
      while (i + l < matchEnd && src[c + l] === src[i + l]) l++;
      if (l > best) { best = l; off = i - c; if (l > 1024) break; }
    }
    return best >= 4 ? [best, off] : [0, 0];
  };
  const more = (v) => { for (; v >= 255; v -= 255) out.push(255); out.push(v); };
  let i = 0, from = 0;
  const emit = (len, off) => {      // 一段原样数据，加一段“和前面第 off 字节起相同”
    const lit = i - from;
    out.push(Math.min(lit, 15) << 4 | (len ? Math.min(len - 4, 15) : 0));
    if (lit >= 15) more(lit - 15);
    for (let k = from; k < i; k++) out.push(src[k]);
    if (len) { out.push(off & 255, off >> 8); if (len >= 19) more(len - 19); }
  };
  while (i <= lastMatch) {
    const [len, off] = find(i);
    if (!len || (len < 64 && find(i + 1)[0] > len + 1)) { i++; continue; }      // 晚一个字节开始更划算
    emit(len, off);
    i += len; from = i;
  }
  i = n;
  emit(0, 0);
  return Buffer.from(out);
}
