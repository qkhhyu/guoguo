// 小兔子和胡萝卜：小草莓的兔耳朵发箍、月亮边的小兔子、游戏里的胡萝卜，都从这里取。文件最后是小伙伴“小兔子”。
import { C, rad, face } from './palette.mjs';

export const FUR = '#FFF7EA', FUR_SHADE = '#E9D8C6', PINK = '#FFA3B1';

// 胡萝卜：叶子在上，尖朝下，中心在 (x, y)，高约 78
export const carrot = (x, y, s = 1, r = 0) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">
  <path d="M-2 -14C-18 -20 -22 -32 -18 -40C-8 -38 0 -28 0 -14Z" fill="#3F7F32"/><path d="M2 -14C18 -20 22 -32 18 -40C8 -38 0 -28 0 -14Z" fill="#5FA544"/><path d="M0 -12C-9 -24 -7 -38 0 -44C7 -38 9 -24 0 -12Z" fill="#8CC95C"/>
  <path d="M-16 -9C-20 7 -9 27 0 34C9 27 20 7 16 -9C10 -19 -10 -19 -16 -9Z" fill="#FF8B2C"/><path d="M16 -9C20 7 9 27 0 34L-3 31C6 22 12 4 8 -16Q13 -14 16 -9Z" fill="#E9671B"/>
  <path d="M-15 3Q-9 7 -3 5M-10 16Q-6 18 -2 17M15 9Q11 12 7 11" fill="none" stroke="#D9590F" stroke-width="2.8" stroke-linecap="round"/><path d="M-9 -9Q-11 -6 -11 -3" fill="none" stroke="#FFD9B0" stroke-width="4" stroke-linecap="round"/></g>`;

// 还没找到的胡萝卜：只留一个白影子
export const carrotGhost = (x, y, s = 1, r = 0) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})" fill="#fff" opacity=".6"><path d="M-16 -9C-20 7 -9 27 0 34C9 27 20 7 16 -9C12 -16 6 -18 3 -18C16 -22 21 -32 18 -40Q12 -39 7 -33Q5 -41 0 -44Q-5 -41 -7 -33Q-12 -39 -18 -40C-21 -32 -16 -22 -3 -18C-6 -18 -12 -16 -16 -9Z"/></g>`;

// 左耳，根部在 (0, 0)。右耳用 flip 镜像
const EAR = {
  up: `<path d="M-13 8C-31 -28 -30 -84 -10 -106C-4 -112 4 -112 10 -106C30 -84 31 -28 13 8Z" fill="${FUR}"/><path d="M13 8C31 -28 30 -84 10 -106C7 -109 4 -110 1 -110C16 -86 18 -30 3 8Z" fill="${FUR_SHADE}"/>
    <path d="M-6 -6C-18 -34 -17 -74 -5 -90Q0 -96 5 -90C17 -74 18 -34 6 -6Z" fill="${PINK}"/>`,
  fold: `<path d="M-13 8C-28 -18 -29 -48 -20 -72L20 -72C27 -48 27 -18 13 8Z" fill="${FUR}"/><path d="M-6 -6C-16 -26 -17 -48 -12 -66L13 -66C17 -48 16 -26 6 -6Z" fill="${PINK}"/>
    <path d="M20 -70C26 -92 -10 -100 -26 -80C-40 -62 -44 -40 -38 -28C-30 -26 -4 -38 20 -70Z" fill="${FUR}"/><path d="M20 -70C-4 -38 -30 -26 -38 -28C-39 -31 -40 -34 -40 -37C-24 -38 0 -50 20 -70Z" fill="${FUR_SHADE}"/>`,
  down: `<path d="M10 -12C-14 -38 -56 -34 -78 -4C-98 24 -106 66 -94 88C-86 100 -70 94 -64 78C-54 50 -34 28 12 14Z" fill="${FUR}"/><path d="M12 14C-34 28 -54 50 -64 78C-68 90 -78 96 -87 94C-72 84 -72 62 -62 44C-48 20 -20 10 10 2Z" fill="${FUR_SHADE}"/>
    <path d="M-8 -6C-28 -20 -54 -14 -70 8C-84 30 -90 58 -84 74C-80 80 -74 76 -72 68C-64 42 -46 18 -8 4Z" fill="${PINK}"/>`,
};
export const ear = (kind, x, y, r = 0, s = 1, flip = false) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${flip ? -s : s} ${s})">${EAR[kind]}</g>`;
// 小图用的耳朵，多一圈描边，放在米色的家长设置页上也看得清
export const earLined = (kind, x, y, r, s, flip) => `<g stroke="#D8BFA4" stroke-width="7" stroke-linejoin="round">${ear(kind, x, y, r, s, flip)}</g>${ear(kind, x, y, r, s, flip)}`;

// 发箍：一条绕过额头的弧线，(cx, y) 是两端的高度，中间往下弯 drop
export const headband = (cx, y, half, drop) => {
  const arc = (dy) => `M${cx - half} ${y + dy}Q${cx} ${y + dy + drop * 2} ${cx + half} ${y + dy}`;
  return `<path d="${arc(7)}" fill="none" stroke="#8E0F2B" stroke-width="15" opacity=".25"/><path d="${arc(0)}" fill="none" stroke="${FUR}" stroke-width="16"/><path d="${arc(5)}" fill="none" stroke="${FUR_SHADE}" stroke-width="6"/>`;
};

// 整只小兔子，脚底在 (0, 0) 附近，高约 190。抱着胡萝卜
export const bunny = (x, y, s = 1, { mood = 'happy' } = {}) => `<g transform="translate(${x} ${y}) scale(${s})">
  ${ear('up', -20, -128, -9, 0.62)}${ear('up', 20, -128, 11, 0.62, true)}
  <ellipse cx="0" cy="-42" rx="44" ry="44" fill="${FUR}"/><path d="M0 2A44 44 0 0 0 44 -44C38 -18 14 -8 -28 -10Q-16 2 0 2Z" fill="${FUR_SHADE}"/>
  <ellipse cx="-22" cy="0" rx="19" ry="10" fill="${FUR}"/><ellipse cx="22" cy="0" rx="19" ry="10" fill="${FUR}"/><path d="M-22 10A19 10 0 0 0 -3 0Q-10 5 -36 5Q-30 10 -22 10ZM22 10A19 10 0 0 0 41 0Q34 5 8 5Q14 10 22 10Z" fill="${FUR_SHADE}"/>
  <ellipse cx="0" cy="-104" rx="52" ry="44" fill="${FUR}"/><path d="M0 -60A52 44 0 0 0 52 -106C44 -80 18 -68 -28 -68Q-16 -60 0 -60Z" fill="${FUR_SHADE}" opacity=".7"/>
  ${face(0, -106, 1, { cheeks: '#FF8F86', mood })}
  ${carrot(0, -36, 0.86, 8)}<ellipse cx="-19" cy="-42" rx="13" ry="9" transform="rotate(24 -19 -42)" fill="${FUR}"/><ellipse cx="19" cy="-40" rx="13" ry="9" transform="rotate(-24 19 -40)" fill="${FUR}"/><path d="M8 -33Q20 -32 30 -46" fill="none" stroke="${FUR_SHADE}" stroke-width="3" stroke-linecap="round"/></g>`;

// ---------- 小伙伴“小兔子” ----------
// 白脸蛋趴在草地上，手里拿着胡萝卜。耳朵和小草莓的发箍共用同一套图；晚上的样子由程序把这张图调暗。
const disc = (fill) => `<rect width="360" height="360" fill="#000"/><circle cx="180" cy="180" r="180" fill="${fill}"/>`;
const NOSE = (x, y, s = 1) => `<g transform="translate(${x} ${y}) scale(${s})"><path d="M0 8V20" stroke="${C.ink}" stroke-width="5" stroke-linecap="round" opacity=".85"/><path d="M-13 -5Q0 -12 13 -5Q12 6 0 12Q-12 6 -13 -5Z" fill="#FF8FA3"/><path d="M-6 -4Q-2 -7 3 -6" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round" opacity=".8"/></g>`;
const blade = (x, y, h, r, c) => `<path transform="translate(${x} ${y}) rotate(${r})" d="M-7 0Q-5 ${-h * 0.6} 0 ${-h}Q5 ${-h * 0.6} 7 0Z" fill="${c}"/>`;
const body = `<defs>${rad('g', [[0, '#C4E88A'], [0.55, '#93CE5C'], [1, '#62A845']], 0.5, 0.3, 0.75)}${rad('f', [[0, '#FFFFFF'], [0.5, FUR], [1, '#F6E7D6']], 0.4, 0.3, 0.8)}</defs>${disc('url(#g)')}
  <clipPath id="c"><circle cx="180" cy="180" r="180"/></clipPath><g clip-path="url(#c)">
  ${[[26, 128, 44, -28], [44, 106, 50, -14], [66, 92, 40, 4], [296, 92, 40, -4], [318, 108, 50, 16], [336, 130, 44, 30]].map(([x, y, h, r], i) => blade(x, y, h, r, i % 2 ? '#7DBB4B' : '#4F9038')).join('')}
  <path d="M180 84C266 84 340 122 348 206C354 284 284 336 180 336C76 336 6 284 12 206C20 122 94 84 180 84Z" fill="url(#f)"/>
  <path d="M348 206C354 284 284 336 180 336C122 336 74 320 44 292C96 316 200 322 270 284C316 258 336 216 334 160Q346 180 348 206Z" fill="${FUR_SHADE}" opacity=".75"/>
  <g stroke="#D9C3AC" stroke-width="4" stroke-linecap="round"><path d="M30 226L56 230M32 250L58 246M330 226L304 230M328 250L302 246"/></g>
  ${NOSE(180, 218)}
  ${carrot(281, 294, 1.22, 38)}<ellipse cx="263" cy="313" rx="21" ry="14" transform="rotate(-20 263 313)" fill="${FUR}"/><path d="M245 321Q262 331 282 312" fill="none" stroke="${FUR_SHADE}" stroke-width="5" stroke-linecap="round"/>
  </g>`;
const peek = `<defs>${rad('f', [[0, '#FFFFFF'], [0.5, FUR], [1, '#F6E7D6']], 0.4, 0.2, 0.8)}</defs>
  <path d="M150 28C236 28 294 74 297 150Q298 172 292 190H8Q2 172 3 150C6 74 64 28 150 28Z" fill="url(#f)" stroke="#D8BFA4" stroke-width="3"/>
  <path d="M297 150Q298 172 292 190H214C254 176 280 140 282 96Q295 120 297 150Z" fill="${FUR_SHADE}" opacity=".75"/>
  <g stroke="#D9C3AC" stroke-width="4" stroke-linecap="round"><path d="M12 150L36 154M264 154L288 150"/></g>${NOSE(150, 136)}`;
const cheek = `<defs>${rad('k', [[0, '#FF8FA3', 0.85], [0.5, '#FF9DAE', 0.6], [1, '#FFA3B1', 0]], 0.5, 0.5, 0.5)}</defs><ellipse cx="30" cy="20" rx="30" ry="20" fill="url(#k)"/>`;
const button = `${earLined('fold', 46, 56, -10, 0.5)}${earLined('up', 86, 56, 10, 0.5, true)}<path d="M66 40C104 40 128 66 130 102H2C4 66 28 40 66 40Z" fill="${FUR}" stroke="#D8BFA4" stroke-width="3.5"/><path d="M130 102C129 88 124 74 114 62C116 80 110 94 100 102Z" fill="${FUR_SHADE}"/>
  <ellipse cx="44" cy="72" rx="6" ry="7.5" fill="${C.ink}"/><ellipse cx="88" cy="72" rx="6" ry="7.5" fill="${C.ink}"/><circle cx="42" cy="69" r="2.3" fill="#fff"/><circle cx="86" cy="69" r="2.3" fill="#fff"/><path d="M59 79Q66 75 73 79Q72 86 66 89Q60 86 59 79Z" fill="#FF8FA3"/><ellipse cx="28" cy="84" rx="9" ry="6" fill="#FF9DAE" opacity=".6"/><ellipse cx="104" cy="84" rx="9" ry="6" fill="#FF9DAE" opacity=".6"/>`;

export const bunnyFriend = [
  ['bunny_body', 360, 360, 0, body],
  ['bunny_peek', 300, 190, 1, peek],
  ['bunny_cheek', 60, 40, 1, cheek],
  ['bunny_button', 132, 102, 1, button],
  ['bunny_pick', 96, 102, 1, bunny(48, 97, 0.49)],
];
