// 小蓝猫：圆脸、蓝灰色的毛、琥珀色的大眼睛，最爱吃小鱼。小伙伴的脸和坐着的小蓝猫都是同一张脸。
// 全部按 360×360 的坐标画：头在 x 34 到 326，头顶 y 106，眼睛 y 216，下巴 y 342，耳根在 (90, 152) 和 (270, 152)。
import { C, lin, rad } from './palette.mjs';

const LINE = '#6A7EA3', EYE_Y = 216;
const line = `stroke="${LINE}" stroke-width="3.5" stroke-linejoin="round" stroke-linecap="round"`;
const defs = `<defs>${rad('ch', [[0, '#C6D3E8'], [0.5, '#A9BAD5'], [1, '#8A9DBF']], 0.42, 0.3, 0.75)}${lin('ce', '#A6B7D3', '#ACBCD7')}${lin('ci', '#FFC4CB', '#F39FAF')}
  <linearGradient id="cs" x1="0.3" y1="0.1" x2="0.95" y2="0.95"><stop offset="0.45" stop-color="#5E719A" stop-opacity="0"/><stop offset="1" stop-color="#5E719A" stop-opacity="0.45"/></linearGradient>
  ${rad('cm', [[0, '#EAF0F9'], [0.75, '#D9E2F0'], [1, '#C5D1E6']], 0.5, 0.35, 0.7)}${rad('cc', [[0, '#FF8FA5', 0.9], [0.55, '#FF9BB0', 0.6], [1, '#FFA9BA', 0]], 0.5, 0.5, 0.5)}${lin('cy', '#F0921F', '#FFD968')}${lin('co', '#FFB25E', '#FF8A4C')}</defs>`;
const at = (x, y, r, s, flip, b) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${flip ? -s : s} ${s})">${b}</g>`;

// 耳朵，根部在 (x, y)，往外歪 lean 度。盖住头的轮廓线以后顺着头的弧度渐渐变透明，和头连成一片；右耳用 flip 镜像
const fade = (id, cx) => rad(id, [[0.874, '#fff', 0], [0.965, '#fff', 1]], cx, 249, 142.5).replace('<radialGradient', '<radialGradient gradientUnits="userSpaceOnUse"');
const ear = (x, y, lean, s, flip = false) => `<defs>${fade('cl', 176)}${fade('cr', 184)}</defs><mask id="${flip ? 'cR' : 'cL'}" maskUnits="userSpaceOnUse" x="0" y="0" width="360" height="360"><rect width="360" height="360" fill="url(#${flip ? 'cr' : 'cl'})"/></mask><g mask="url(#${flip ? 'cR' : 'cL'})">
  ${at(x, y, flip ? lean : -lean, s, flip, `<path d="M-54 46C-50 8 -37 -34 -17 -57C-8 -68 7 -68 16 -57C36 -34 51 8 56 46Z" fill="url(#ce)" ${line}/><path d="M-32 40C-29 12 -20 -20 -8 -36C-3 -42 3 -42 8 -36C21 -20 31 12 34 40Z" fill="url(#ci)"/>`)}</g>`;
// 一张耳朵图。left：图的左边在屏幕上的位置
const earArt = (left, dx, lean, s, flip) => `${defs}<g transform="translate(${-left} -68)">${ear(flip ? 270 - dx : 90 + dx, 152, lean, s, flip)}</g>`;

const HEAD = 'M180 342C140 342 104 338 76 320C40 296 28 256 39 212C52 156 106 106 180 106C254 106 308 156 321 212C332 256 320 296 284 320C256 338 220 342 180 342Z';
const whiskers = [[64, 247, 38, 240, 12, 240], [62, 264, 36, 262, 12, 266], [68, 281, 44, 284, 24, 293]].map((p) => `M${p[0]} ${p[1]}Q${p[2]} ${p[3]} ${p[4]} ${p[5]}M${360 - p[0]} ${p[1]}Q${360 - p[2]} ${p[3]} ${360 - p[4]} ${p[5]}`).join('');
const head = `<path d="${HEAD}" fill="url(#ch)"/><path d="${HEAD}" fill="url(#cs)" ${line}/>
  <path d="M180 240C196 226 238 230 240 260C241 284 206 292 180 278C154 292 119 284 120 260C122 230 164 226 180 240Z" fill="url(#cm)"/><path d="${whiskers}" fill="none" stroke="${LINE}" stroke-width="3" stroke-linecap="round" opacity=".85"/>`;
const nose = (y = EYE_Y) => `<path d="M167 ${y + 13}Q180 ${y + 7} 193 ${y + 13}Q194 ${y + 20} 180 ${y + 27}Q166 ${y + 20} 167 ${y + 13}Z" fill="#5B6A8C"/><ellipse cx="175" cy="${y + 14}" rx="4" ry="2.4" fill="#fff" opacity=".55"/>`;
const paw = (x, y, r) => `<g transform="translate(${x} ${y}) rotate(${r})"><path d="M-27 4C-28 -14 -14 -22 0 -22C14 -22 28 -14 27 4C26 18 14 21 0 21C-14 21 -26 18 -27 4Z" fill="#BAC8DF" ${line}/><path d="M-9 8V15M8 8V15" stroke="${LINE}" stroke-width="4" stroke-linecap="round"/></g>`;

// 静态画面里的脸。会动的那张由 ui/friend.c 画，两边的比例要一样
const catFace = (y = EYE_Y) => [120, 240].map((x) => `<ellipse cx="${x}" cy="${y}" rx="28" ry="30" fill="${C.ink}"/><ellipse cx="${x}" cy="${y}" rx="24" ry="26" fill="url(#cy)"/><ellipse cx="${x}" cy="${y}" rx="17.5" ry="20.5" fill="${C.ink}"/><ellipse cx="${x - 8}" cy="${y - 11}" rx="9.5" ry="10.5" fill="#fff"/><circle cx="${x + 9}" cy="${y + 11}" r="5" fill="#fff"/><ellipse cx="${x < 180 ? 84 : 276}" cy="${y + 40}" rx="30" ry="20" fill="url(#cc)"/>`).join('')
  + nose(y) + `<path d="M158 ${y + 29}a11 11 0 0 0 22 0a11 11 0 0 0 22 0" fill="none" stroke="${C.ink}" stroke-width="6" stroke-linecap="round"/>`;
const bust = (y) => `${head}${ear(90, 152, 27, 0.96)}${ear(270, 152, 27, 0.96, true)}${catFace(y)}`;

// 只有头。两眼的中点在 (x, y)
export const catHead = (x, y, s) => `${defs}<g transform="translate(${x} ${y}) scale(${s}) translate(-180 ${-EYE_Y})">${bust()}</g>`;

// 小鱼：头朝左，中心在 (x, y)，长约 80
export const fish = (x, y, s = 1, r = 0) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})"><path d="M20 0C28 -14 38 -20 46 -18C44 -8 43 -3 40 0C43 3 44 8 46 18C38 20 28 14 20 0Z" fill="#F47B3E" stroke="#DE6530" stroke-width="2.6" stroke-linejoin="round"/>
  <path d="M-38 2C-30 -20 6 -26 28 -2C30 0 30 2 28 4C8 26 -28 22 -38 2Z" fill="#FF9A50" stroke="#DE6530" stroke-width="2.6" stroke-linejoin="round"/><path d="M-36 5C-26 20 6 22 26 5C8 12 -16 12 -36 5Z" fill="#FFE3B8" opacity=".9"/>
  <circle cx="-22" cy="-3" r="4.4" fill="${C.ink}"/><circle cx="-23.5" cy="-4.6" r="1.6" fill="#fff"/><path d="M-10 -12Q-16 0 -10 11M2 -6q5 5 0 10M13 -5q5 5 0 9" fill="none" stroke="#DE6530" stroke-width="2.6" stroke-linecap="round"/></g>`;

// 大鱼：顺着屏幕下沿弯过去，左边是头，右边是尾巴
const bigFish = `<path d="M280 304C286 286 294 266 310 254C319 260 321 268 318 277C326 273 336 274 341 280C336 298 316 310 292 317Z" fill="#F47B3E" stroke="#DE6530" stroke-width="3" stroke-linejoin="round"/><path d="M294 300Q304 288 309 274M300 306Q314 300 324 288" fill="none" stroke="#DE6530" stroke-width="3" stroke-linecap="round" opacity=".7"/>
  <path d="M49 298C46 288 52 279 64 278C80 277 94 284 110 291C164 312 236 312 290 296C304 300 304 316 294 326C260 352 222 366 176 366C116 366 62 334 49 298Z" fill="url(#co)" stroke="#DE6530" stroke-width="3" stroke-linejoin="round"/>
  <path d="M60 318C96 350 132 366 176 366C222 366 262 352 290 330C250 340 210 344 170 342C128 340 92 332 60 318Z" fill="#FFE3B8" opacity=".9"/>
  <circle cx="75" cy="295" r="7.5" fill="${C.ink}"/><circle cx="72.4" cy="292.4" r="2.8" fill="#fff"/><path d="M55 303Q60 310 67 308" fill="none" stroke="${C.ink}" stroke-width="3.6" stroke-linecap="round"/>
  <g fill="none" stroke="#DE6530" stroke-width="4" stroke-linecap="round" opacity=".85"><path d="M154 317q8 8 0 16M178 319q8 8 0 16M202 317q8 8 0 16"/></g>`;

// 坐着的小蓝猫，抱着小鱼。脚底中点在 (x, y)，高约 156
const BODY = 'M180 306C118 306 92 366 98 412C104 442 142 448 180 448C218 448 256 442 262 412C268 366 242 306 180 306Z';
const TAIL = 'M246 430C292 436 322 408 314 372C310 356 296 352 288 360';
const cat = (x, y, s = 1) => `${defs}<g transform="translate(${x} ${y}) scale(${0.43 * s}) translate(-180 -452)">
  <path d="${TAIL}" fill="none" stroke="${LINE}" stroke-width="33" stroke-linecap="round"/><path d="${TAIL}" fill="none" stroke="#9DAFCD" stroke-width="26" stroke-linecap="round"/>
  <path d="${BODY}" fill="#A9BAD5"/><path d="${BODY}" fill="url(#cs)" ${line}/><path d="M180 336C146 336 132 380 142 420Q180 436 218 420C228 380 214 336 180 336Z" fill="#CBD7E9"/>
  <ellipse cx="136" cy="438" rx="36" ry="19" fill="#BAC8DF" ${line}/><ellipse cx="224" cy="438" rx="36" ry="19" fill="#BAC8DF" ${line}/>
  ${bust()}${fish(178, 392, 1.5, -4)}${at(140, 388, 24, 0.78, false, paw(0, 0, 0))}${at(222, 386, -24, 0.78, false, paw(0, 0, 0))}</g>`;

const print = (x, y, r, s) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})" fill="#FFF6DF" opacity=".8"><ellipse cy="6" rx="11" ry="9"/><circle cx="-13" cy="-5" r="5"/><circle cx="-5" cy="-13" r="5"/><circle cx="6" cy="-13" r="5"/><circle cx="14" cy="-4" r="5"/></g>`;
const body = `${defs}<defs>${rad('g', [[0, '#FFF2D2'], [0.6, '#FFDFA3'], [1, '#FFC374']], 0.5, 0.4, 0.7)}</defs><rect width="360" height="360" fill="url(#g)"/>${print(180, 46, 0, 1)}${print(26, 160, -20, 0.8)}${print(334, 164, 20, 0.8)}
  ${head}${nose()}${bigFish}${paw(116, 304, -6)}${paw(244, 304, 6)}`;

export const catFriend = [
  ['cat_body', 360, 360, 0, body],
  ['cat_head', 300, 200, 1, `${defs}<g transform="translate(-30 -88)">${head}${nose()}</g>`],      // 晚上盖着被子睡觉时的头，叠在 (30, 88)
  ['cat_cheek', 60, 40, 1, `${defs}<ellipse cx="30" cy="20" rx="30" ry="20" fill="url(#cc)"/>`],
  ['cat_button', 132, 78, 1, `${defs}<g transform="translate(66 0) scale(0.43) translate(-180 -64)">${bust(188)}</g>`],
  ['cat_paw', 60, 48, 1, paw(30, 24, 0)],
  ['cat_pick', 96, 102, 1, `${defs}<g transform="translate(48 8) scale(0.3) translate(-180 -60)">${bust()}</g>`],
  ['cat', 130, 160, 1, cat(62, 156)],
  ['fish', 40, 40, 1, fish(19, 20, 0.44, -16)],      // 小被子上的花样
  // 耳朵：每张图里耳根的位置写在 ui/theme.c
  ['cat_ear_l', 124, 146, 1, earArt(14, 0, 27, 0.96)],
  ['cat_ear_r', 124, 146, 1, earArt(222, 0, 27, 0.96, true)],
  ['cat_ear_l_up', 124, 146, 1, earArt(14, 4, 17, 1)],
  ['cat_ear_r_up', 124, 146, 1, earArt(222, 4, 17, 1, true)],
  ['cat_ear_l_down', 142, 124, 1, earArt(14, 0, 58, 0.92)],
  ['cat_ear_r_down', 142, 124, 1, earArt(204, 0, 58, 0.92, true)],
];
