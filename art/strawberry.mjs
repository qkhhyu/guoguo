// 小草莓，戴着兔耳朵发箍，别着胡萝卜。前 9 张和小柿子一样，另外多 6 张兔耳朵和 1 张选角色用的小图，见 ui/theme.c。
import { C, lin, rad, face } from './palette.mjs';
import { carrot, ear, earLined, headband } from './bunny.mjs';

const FULL = 360, RED = '#F0414F', DEEP = '#C31B38', SEED = '#FFE08A';
const G = ['#3F7F32', '#5FA544', '#8CC95C'];

// 籽：一颗小水滴，下面压一个浅坑。脸和叶子的位置留空。
const seed = (x, y, r = 0, s = 1, c = SEED) => `<g transform="translate(${x.toFixed(1)} ${y.toFixed(1)}) rotate(${r.toFixed(0)}) scale(${s})"><ellipse cx="1" cy="2" rx="8" ry="11" fill="#9E1230" opacity=".28"/><path d="M0-8.5C5.5-3 5.5 5 0 8C-5.5 5-5.5-3 0-8.5Z" fill="${c}"/><path d="M-1.5-4C-3.5-1-3.5 2-2 4" stroke="#fff" stroke-width="1.6" fill="none" stroke-linecap="round" opacity=".8"/></g>`;
const seeds = (cx, w, h, skip, color) => {
  let out = '';
  for (let j = 0, y = 18; y < h; y += 40, j++) for (let x = cx - 290 + (j % 2) * 29; x < w + 20; x += 58)
    if (!skip(x, y)) out += seed(x, y, (cx - x) * 0.09, 1, color);
  return out;
};
const inOval = (x, y, cx, cy, rx, ry) => ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 < 1;
const bandY = (x) => 90 + 60 * (x - 16) * (344 - x) / 328 ** 2 * 2;
const skipFull = (x, y) => Math.hypot(x - 180, y - 180) > 168 || inOval(x, y, 180, 204, 142, 64) || inOval(x, y, 180, 40, 112, 62) || Math.abs(y - bandY(x) - 3) < 21 || Math.hypot(x - 280, y - 118) < 34;

// 尖尖的萼片
const sepal = (a, len, w, c, x = 120, y = 50) => `<g transform="translate(${x} ${y}) rotate(${a})"><path d="M-6 0C${len * 0.2} ${-w * 0.62} ${len * 0.62} ${-w * 0.5} ${len} 0C${len * 0.62} ${w * 0.5} ${len * 0.2} ${w * 0.62} -6 0Z" fill="${c}"/><path d="M6 0H${len * 0.72}" stroke="#2F6627" stroke-width="2.6" stroke-linecap="round" opacity=".45"/></g>`;
const crown = (spread, lens) => {
  const order = [[-3, 0], [3, 0], [-2, 1], [2, 1], [-1, 2], [1, 2], [0, 1]];
  return `<path d="M116 52C118 34 112 20 120 2" fill="none" stroke="#4C8A39" stroke-width="13" stroke-linecap="round"/>` +
    order.map(([k, c]) => sepal(90 - k * spread, lens[Math.abs(k)], [36, 40, 40, 38][Math.abs(k)], G[c])).join('');
};
const leaf = crown(32, [58, 66, 84, 98]), leafUp = crown(38, [58, 68, 88, 98]), leafDown = crown(24, [60, 62, 76, 92]);

const flower = (x, y, s) => `<g transform="translate(${x} ${y}) scale(${s})">${[0, 72, 144, 216, 288].map(a => `<ellipse cx="0" cy="-13" rx="10" ry="12.5" transform="rotate(${a})" fill="#fff"/>`).join('')}<circle r="8" fill="#FFC83D"/><circle cx="-2" cy="-2" r="3" fill="#FFE79A"/></g>`;

const deco = `${headband(180, 90, 164, 30)}${flower(62, 110, 0.95)}${carrot(287, 105, 1.02, 30)}`;
const disc = (fill) => `<rect width="360" height="360" fill="#000"/><circle cx="180" cy="180" r="180" fill="${fill}"/>`;
const body = `<defs>${rad('b', [[0, '#FF8480'], [0.4, '#F9545C'], [0.78, RED], [1, DEEP]], 0.36, 0.3, 0.82)}</defs>${disc('url(#b)')}
  <path d="M180 360A180 180 0 0 0 358 204C330 292 250 330 150 330C110 330 74 318 46 300A180 180 0 0 0 180 360Z" fill="${DEEP}" opacity=".45"/>
  <path d="M70 52Q112 112 180 104Q248 112 290 52Q180 6 70 52Z" fill="#8E0F2B" opacity=".22"/>
  ${seeds(180, 360, 360, skipFull)}
  <path d="M34 172C36 120 62 78 96 56" fill="none" stroke="#FFD5D0" stroke-width="13" stroke-linecap="round" opacity=".75"/><circle cx="33" cy="200" r="6.5" fill="#FFD5D0" opacity=".75"/>
  ${deco}`;
// 夜里把发箍和胡萝卜一起调暗
const dim = `<filter id="d"><feColorMatrix values=".5 0 0 0 .05 0 .44 0 0 .03 0 0 .56 0 .12 0 0 0 1 0"/></filter>`;
const night = `<defs>${dim}${rad('b', [[0, '#B8475C'], [0.4, '#8E2F4B'], [0.78, '#561F41'], [1, '#2C1438']], 0.34, 0.28, 0.85)}</defs>${disc('url(#b)')}
  <path d="M180 360A180 180 0 0 0 358 204C330 292 250 330 150 330C110 330 74 318 46 300A180 180 0 0 0 180 360Z" fill="#220F33" opacity=".45"/>
  <g opacity=".5">${seeds(180, 360, 360, skipFull, '#E0A878')}</g>
  <path d="M34 172C36 120 62 78 96 56" fill="none" stroke="#D9CCF2" stroke-width="11" stroke-linecap="round" opacity=".45"/><circle cx="33" cy="200" r="6" fill="#D9CCF2" opacity=".45"/><g filter="url(#d)">${deco}</g>`;

const berry = 'M150 32C104 18 40 34 16 86C-4 132 14 176 30 200H270C286 176 304 132 284 86C260 34 196 18 150 32Z';
const peek = `<defs>${rad('b', [[0, '#FF8480'], [0.45, '#F9545C'], [1, RED]], 0.4, 0.2, 0.8)}<clipPath id="p"><path d="${berry}"/></clipPath></defs><path d="${berry}" fill="url(#b)"/>
  <g clip-path="url(#p)"><path d="M46 62Q100 116 150 104Q200 116 254 62Q150 10 46 62Z" fill="#8E0F2B" opacity=".2"/>${seeds(150, 300, 190, (x, y) => inOval(x, y, 150, 128, 122, 56) || inOval(x, y, 150, 52, 96, 44) || Math.hypot(x - 248, y - 92) < 34)}</g>
  <path d="M30 138C32 104 48 78 74 62" fill="none" stroke="#FFD5D0" stroke-width="10" stroke-linecap="round" opacity=".75"/>${carrot(252, 84, 0.8, 34)}`;

const cheek = `<defs>${rad('k', [[0, '#FFC2C6', 0.9], [0.55, '#FFB0B8', 0.65], [1, '#FFB0B8', 0]], 0.5, 0.5, 0.5)}</defs><ellipse cx="30" cy="20" rx="30" ry="20" fill="url(#k)"/>`;
const smallCrown = (x, y, s) => `<g transform="translate(${x} ${y}) scale(${s}) translate(-120 -50)">${leaf}</g>`;
const button = `<defs>${lin('b', '#FF6B70', RED)}</defs>${earLined('fold', 46, 58, -10, 0.5)}${earLined('up', 86, 58, 10, 0.5, true)}<g transform="translate(0 30)"><ellipse cx="66" cy="70" rx="62" ry="54" fill="#fff"/><ellipse cx="66" cy="72" rx="55" ry="50" fill="url(#b)"/>
  ${seed(24, 66, 14, 0.6)}${seed(108, 66, -14, 0.6)}${smallCrown(66, 24, 0.42)}
  <ellipse cx="42" cy="54" rx="5.5" ry="7" fill="${C.ink}"/><ellipse cx="90" cy="54" rx="5.5" ry="7" fill="${C.ink}"/><circle cx="40" cy="51" r="2" fill="#fff"/><circle cx="88" cy="51" r="2" fill="#fff"/></g>`;
const mini = `${earLined('fold', 46, 76, -10, 0.6)}${earLined('up', 78, 76, 10, 0.6, true)}<g transform="translate(0 44)"><path d="M62 131C34 118 4 86 6 56C8 32 38 24 62 32C86 24 116 32 118 56C120 86 90 118 62 131Z" fill="${RED}"/><path d="M62 131C90 118 120 86 118 56C117 46 112 40 106 36C110 74 84 106 44 121Q54 128 62 131Z" fill="${DEEP}" opacity=".6"/>
  ${[[24, 52], [100, 52], [36, 104], [62, 116], [88, 104], [62, 46]].map(([x, y]) => seed(x, y, (62 - x) * 0.2, 0.62)).join('')}${smallCrown(62, 28, 0.5)}${face(62, 76, 0.86, { cheeks: '#FFC2C6' })}${carrot(100, 112, 0.5, 28)}</g>`;

// 兔耳朵：平时一只折着、一只竖着；听的时候都竖起来；困了垂到脸两边。同一姿势左右两张的尺寸一样，耳根位置左右对称
const EW = 100, EH = 120, DW = 124, DH = 140;

export const strawberry = [
  ['strawberry_body', FULL, FULL, 0, body],
  ['strawberry_night', FULL, FULL, 0, night],
  ['strawberry_peek', 300, 190, 1, peek],
  ['strawberry_leaf', 240, 116, 1, leaf],
  ['strawberry_leaf_up', 240, 116, 1, leafUp],
  ['strawberry_leaf_down', 240, 116, 1, leafDown],
  ['strawberry_cheek', 60, 40, 1, cheek],
  ['strawberry_button', 132, 102, 1, button],
  ['strawberry_mini', 124, 176, 1, mini],
  ['strawberry_pick', 124, 132, 1, `<g transform="translate(18 5) scale(0.71)">${mini}</g>`],
  ['strawberry_ear_l', EW, EH, 1, ear('fold', 60, 108, -9, 0.98)],
  ['strawberry_ear_r', EW, EH, 1, ear('up', EW - 60, 108, 9, 0.94, true)],
  ['strawberry_ear_l_up', EW, EH, 1, ear('up', 60, 108, -5, 0.96)],
  ['strawberry_ear_r_up', EW, EH, 1, ear('up', EW - 60, 108, 5, 0.96, true)],
  ['strawberry_ear_l_down', DW, DH, 1, ear('down', 108, 38)],
  ['strawberry_ear_r_down', DW, DH, 1, ear('down', DW - 108, 38, 0, 1, true)],
];
