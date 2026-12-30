// 小兔子和胡萝卜。前半是胡萝卜和小草莓的兔耳朵发箍，后半是小兔子：小伙伴的脸、站着的小兔子，都是同一张脸。
import { C, lin, rad, cloud } from './palette.mjs';

export const FUR = '#FFF7EA', FUR_SHADE = '#E9D8C6', PINK = '#FFA3B1';

// 胡萝卜：叶子在上，尖朝下，中心在 (x, y)，高约 78
export const carrot = (x, y, s = 1, r = 0) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">
  <path d="M-2 -14C-18 -20 -22 -32 -18 -40C-8 -38 0 -28 0 -14Z" fill="#3F7F32"/><path d="M2 -14C18 -20 22 -32 18 -40C8 -38 0 -28 0 -14Z" fill="#5FA544"/><path d="M0 -12C-9 -24 -7 -38 0 -44C7 -38 9 -24 0 -12Z" fill="#8CC95C"/>
  <path d="M-16 -9C-20 7 -9 27 0 34C9 27 20 7 16 -9C10 -19 -10 -19 -16 -9Z" fill="#FF8B2C"/><path d="M16 -9C20 7 9 27 0 34L-3 31C6 22 12 4 8 -16Q13 -14 16 -9Z" fill="#E9671B"/>
  <path d="M-15 3Q-9 7 -3 5M-10 16Q-6 18 -2 17M15 9Q11 12 7 11" fill="none" stroke="#D9590F" stroke-width="2.8" stroke-linecap="round"/><path d="M-9 -9Q-11 -6 -11 -3" fill="none" stroke="#FFD9B0" stroke-width="4" stroke-linecap="round"/></g>`;

// 还没找到的胡萝卜：只留一个白影子
export const carrotGhost = (x, y, s = 1, r = 0) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})" fill="#fff" opacity=".6"><path d="M-16 -9C-20 7 -9 27 0 34C9 27 20 7 16 -9C12 -16 6 -18 3 -18C16 -22 21 -32 18 -40Q12 -39 7 -33Q5 -41 0 -44Q-5 -41 -7 -33Q-12 -39 -18 -40C-21 -32 -16 -22 -3 -18C-6 -18 -12 -16 -16 -9Z"/></g>`;

// 发箍上的左耳，根部在 (0, 0)。右耳用 flip 镜像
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

// ---------- 小兔子 ----------
// 可爱的要点：头大、脸圆、额头高；五官靠下，挤在一起；眼睛又大又亮；线条用粉色，不用黑色。
// 全部按 360×360 的坐标画：头在 x 40 到 320，头顶 y 88，眼睛 y 216，下巴 y 340，耳根在 (133, 124) 和 (227, 124)。
const LINE = '#E9C3CB', TINT = '#F6DDE1', EYE_Y = 216;
const defs = `<defs>${lin('bw', '#FFFFFF', '#FFF3F1')}${lin('bp', '#FFC9D3', '#FF93A9')}${rad('bh', [[0, '#FFFFFF'], [0.55, '#FFFDFB'], [1, '#FCE9E8']], 0.42, 0.34, 0.72)}<linearGradient id="bs" x1="0.3" y1="0.1" x2="0.95" y2="0.95"><stop offset="0.45" stop-color="#F2C6D0" stop-opacity="0"/><stop offset="1" stop-color="#EFBAC7" stop-opacity="0.75"/></linearGradient>${rad('bc', [[0, '#FF8FA8', 0.8], [0.55, '#FF9FB2', 0.5], [1, '#FFA9BA', 0]], 0.5, 0.5, 0.5)}</defs>`;
const at = (x, y, r, s, flip, b) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${flip ? -s : s} ${s})">${b}</g>`;

// 左耳，根部在 (0, 0)
const line = `stroke="${LINE}" stroke-width="3.5" stroke-linejoin="round"`;
const BUN_EAR = {
  up: `<path d="M-25 20C-42 -22 -42 -74 -25 -100C-13 -118 13 -118 25 -100C42 -74 42 -22 25 20Z" fill="url(#bw)" ${line}/><path d="M-14 14C-25 -22 -26 -64 -14 -84C-7 -94 7 -94 14 -84C26 -64 25 -22 14 14Z" fill="url(#bp)"/>`,
  fold: `<path d="M-25 20C-38 -10 -40 -42 -34 -68L30 -76C40 -46 38 -14 25 20Z" fill="url(#bw)" ${line}/><path d="M-14 14C-23 -14 -25 -40 -20 -60L18 -64C25 -40 24 -14 14 14Z" fill="url(#bp)"/>
    <path d="M31 -72C36 -100 4 -112 -22 -98C-44 -86 -60 -62 -60 -42C-60 -26 -44 -22 -34 -32C-18 -46 6 -46 31 -72Z" fill="url(#bw)" ${line}/><path d="M29 -71C6 -48 -18 -48 -35 -34C-44 -26 -56 -28 -58 -42C-40 -40 -10 -56 29 -71Z" fill="${TINT}"/>`,
  down: `<path d="M20 -8C6 -30 -30 -36 -56 -14C-84 12 -98 62 -90 98C-84 122 -56 122 -46 100C-36 72 -22 44 14 22C22 14 24 2 20 -8Z" fill="url(#bw)" ${line}/><path d="M-4 0C-20 -12 -38 -8 -52 8C-70 32 -80 68 -76 92C-72 104 -60 102 -56 90C-48 60 -32 32 -2 14Z" fill="url(#bp)"/>`,
};

// 小草莓发卡，别在右耳根
const clip = `<g transform="translate(238 122) rotate(18) scale(0.95)"><path d="M0 20C-14 14 -21 2 -18 -8C-15 -16 -6 -16 0 -12C6 -16 15 -16 18 -8C21 2 14 14 0 20Z" fill="#F0414F"/><path d="M0 20C14 14 21 2 18 -8Q17 -11 15 -13C16 0 8 12 -5 17Q-3 19 0 20Z" fill="#C92440"/><g fill="#FFE08A">${[[-9, -2], [0, 2], [9, -2], [-4, 10], [5, 10]].map(([x, y]) => `<ellipse cx="${x}" cy="${y}" rx="1.7" ry="2.4"/>`).join('')}</g>
  <path d="M0 -11C-6 -17 -14 -16 -18 -10C-11 -7 -7 -7 -4 -4Q-1 -6 0 -4Q1 -6 4 -4C7 -7 11 -7 18 -10C14 -16 6 -17 0 -11Z" fill="#5FA544"/><path d="M0 -10V-19" stroke="#4C8A39" stroke-width="3" stroke-linecap="round"/></g>`;

// 头和头顶那撮毛
const HEAD = 'M180 340C146 340 114 334 88 319C42 292 30 238 48 190C64 148 104 120 148 111C152 100 164 95 172 101C176 88 194 85 200 98C210 94 220 101 221 112C262 122 297 150 312 190C330 238 318 292 272 319C246 334 214 340 180 340Z';
const head = `<path d="${HEAD}" fill="url(#bh)"/><path d="${HEAD}" fill="url(#bs)" ${line}/>
  <path d="M172 101Q168 112 173 124M200 98Q203 110 197 122" fill="none" stroke="${LINE}" stroke-width="3.5" stroke-linecap="round"/>${clip}`;
const nose = (y = EYE_Y) => `<path d="M169 ${y + 12}Q180 ${y + 6} 191 ${y + 12}Q192 ${y + 20} 180 ${y + 26}Q168 ${y + 20} 169 ${y + 12}Z" fill="#FF7F98"/>`;
const paw = (x, y, r) => `<g transform="translate(${x} ${y}) rotate(${r})"><path d="M-27 4C-28 -14 -14 -22 0 -22C14 -22 28 -14 27 4C26 18 14 21 0 21C-14 21 -26 18 -27 4Z" fill="#fff" ${line}/><path d="M-9 8V15M8 8V15" stroke="${LINE}" stroke-width="4" stroke-linecap="round"/></g>`;

// 静态画面里的脸。会动的那张由 ui/friend.c 画，两边的比例要一样
const bunFace = (mood = 'happy', y = EYE_Y) => [120, 240].map((x) => (mood === 'sleep' ? `<path d="M${x - 21} ${y}a23 23 0 0 0 42 0" fill="none" stroke="${C.ink}" stroke-width="9" stroke-linecap="round"/>`
  : `<ellipse cx="${x}" cy="${y}" rx="24" ry="28" fill="${C.ink}"/><ellipse cx="${x - 7}" cy="${y - 11}" rx="9" ry="10" fill="#fff"/><circle cx="${x + 8}" cy="${y + 11}" r="4.5" fill="#fff"/>`) + `<ellipse cx="${x < 180 ? 92 : 268}" cy="${y + 38}" rx="30" ry="20" fill="url(#bc)"/>`).join('')
  + nose(y) + `<path d="M158 ${y + 29}a11 11 0 0 0 22 0a11 11 0 0 0 22 0" fill="none" stroke="${C.ink}" stroke-width="6" stroke-linecap="round"/>`;
const bust = (mood) => at(133, 124, -7, 0.98, false, BUN_EAR.fold) + at(227, 124, 7, 0.98, true, BUN_EAR.up) + head + bunFace(mood);

// 只有头，两只耳朵都竖着，往外张开 lean 度。两眼的中点在 (x, y)
export const bunnyHead = (x, y, s, lean) => `${defs}<g transform="translate(${x} ${y}) scale(${s}) translate(-180 ${-EYE_Y})">${at(133, 124, -lean, 0.98, false, BUN_EAR.up)}${at(227, 124, lean, 0.98, true, BUN_EAR.up)}${head}${bunFace()}</g>`;

const BODY = 'M180 312C114 312 90 372 98 414C104 442 142 448 180 448C218 448 256 442 262 414C270 372 246 312 180 312Z';
// 整只小兔子，抱着胡萝卜。脚底中点在 (x, y)，高约 190
export const bunny = (x, y, s = 1, { mood = 'happy' } = {}) => `${defs}<g transform="translate(${x} ${y}) scale(${0.43 * s}) translate(-180 -452)">
  <path d="${BODY}" fill="#fff"/><path d="${BODY}" fill="url(#bs)" ${line}/>
  <ellipse cx="138" cy="438" rx="36" ry="20" fill="#fff" ${line}/><ellipse cx="222" cy="438" rx="36" ry="20" fill="#fff" ${line}/>
  ${bust(mood)}${carrot(180, 388, 1.5, 6)}${at(143, 384, 28, 0.8, false, paw(0, 0, 0))}${at(217, 382, -28, 0.8, false, paw(0, 0, 0))}</g>`;

// 大胡萝卜：顺着屏幕下沿弯过去，左边是尖，右边是叶子
const bigCarrot = `<defs>${lin('bo', '#FFA550', '#F47A1E')}</defs>
  <path d="M292 304C286 276 296 254 312 242C324 256 322 282 304 306Z" fill="#3F7F32"/><path d="M296 308C306 288 322 280 336 280C335 296 322 310 302 315Z" fill="#5FA544"/><path d="M294 305C300 280 316 262 335 258C338 278 324 300 301 312Z" fill="#8CC95C"/>
  <path d="M46 276C40 270 32 278 36 288C58 338 112 368 180 368C238 368 288 348 304 320C312 304 298 288 280 292C246 304 214 308 180 308C128 308 82 298 46 276Z" fill="url(#bo)" stroke="#DE6A18" stroke-width="3"/>
  <path d="M80 296Q80 308 88 316M276 298Q284 308 280 320M150 310Q154 317 151 325M208 309Q212 316 209 323" fill="none" stroke="#DB611B" stroke-width="5" stroke-linecap="round"/><path d="M56 288Q68 296 82 301" fill="none" stroke="#FFD3A4" stroke-width="7" stroke-linecap="round" opacity=".9"/>`;

const body = `${defs}<defs>${rad('g', [[0, '#E6F7FF'], [0.6, '#BFE8FC'], [1, '#8ACDF1']], 0.5, 0.4, 0.7)}</defs><rect width="360" height="360" fill="url(#g)"/><g opacity=".8">${cloud(16, 198, 0.62, '#fff')}${cloud(292, 178, 0.5, '#fff')}</g>
  ${head}${nose()}${bigCarrot}${paw(116, 302, -6)}${paw(244, 302, 6)}`;
const button = `${defs}<g transform="translate(66 0) scale(0.43) translate(-180 -4)">${at(133, 128, -9, 0.82, false, BUN_EAR.fold)}${at(227, 128, 9, 0.82, true, BUN_EAR.up)}${head}${bunFace('happy', 186)}</g>`;

export const bunnyFriend = [
  ['bunny_body', 360, 360, 0, body],
  ['bunny_cap', 168, 64, 1, `${defs}<g transform="translate(-96 -88)">${head}</g>`],      // 盖住耳根的头发，叠在 (96, 88)
  ['bunny_head', 300, 200, 1, `${defs}<g transform="translate(-30 -88)">${head}${nose()}</g>`],      // 晚上盖着被子睡觉时的头，叠在 (30, 88)
  ['bunny_cheek', 60, 40, 1, `${defs}<ellipse cx="30" cy="20" rx="30" ry="20" fill="url(#bc)"/>`],
  ['bunny_button', 132, 102, 1, button],
  ['bunny_paw', 60, 48, 1, paw(30, 24, 0)],      // 晚上搭在被子边上
  ['bunny_pick', 96, 102, 1, `${defs}<g transform="translate(48 1) scale(0.3) translate(-180 -4)">${bust()}</g>`],
  // 耳朵：每张图里耳根的位置写在 ui/theme.c
  ['bunny_ear_l', 120, 144, 1, defs + at(72, 120, -7, 0.98, false, BUN_EAR.fold)],
  ['bunny_ear_l_up', 100, 144, 1, defs + at(54, 120, -5, 0.98, false, BUN_EAR.up)],
  ['bunny_ear_r_up', 100, 144, 1, defs + at(46, 120, 7, 0.98, true, BUN_EAR.up)],
  ['bunny_ear_l_down', 124, 160, 1, defs + at(98, 36, 0, 0.98, false, BUN_EAR.down)],
  ['bunny_ear_r_down', 124, 160, 1, `${defs}${at(26, 36, 0, 0.98, true, BUN_EAR.down)}<g transform="translate(-201 -88)">${clip}</g>`],
];
