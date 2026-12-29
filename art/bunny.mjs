// 小兔子和胡萝卜：小草莓的兔耳朵发箍、月亮边的小兔子、游戏里的胡萝卜，都从这里取。
import { face } from './palette.mjs';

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
