// “拔萝卜”这一页：桌面上是一篮胡萝卜，点开是小兔子的菜地。
import { C, lin, rad, cloud } from './palette.mjs';
import { FUR, FUR_SHADE, PINK, bunny, carrot } from './bunny.mjs';

const FULL = 360, SOIL = '#9A6236', SOIL_DARK = '#6E4223', SOIL_LIGHT = '#B67C48';
const disc = (fill) => `<rect width="360" height="360" fill="#000"/><circle cx="180" cy="180" r="180" fill="${fill}"/>`;

// 编出来的篮子边：一圈斜着的藤条
const rim = Array.from({ length: 34 }, (_, i) => {
  const a = i * 360 / 34;
  return `<g transform="rotate(${a} 180 180) translate(180 16)"><ellipse rx="24" ry="11.5" transform="rotate(26)" fill="${i % 2 ? '#D99A55' : '#C07F3E'}"/><path d="M-15 -9Q0 -7 13 3" fill="none" stroke="#F2C489" stroke-width="3.5" stroke-linecap="round" opacity=".8"/></g>`;
}).join('');
const homeBasket = `<defs>${rad('i', [[0, '#8A5529'], [0.7, '#6B3F1D'], [1, '#4A2A12']], 0.5, 0.4, 0.6)}</defs>${disc('url(#i)')}
  <clipPath id="c"><circle cx="180" cy="180" r="180"/></clipPath><g clip-path="url(#c)">
  ${[[84, 178, 2.1, -40], [276, 178, 2.1, 40], [126, 140, 2.2, -20], [234, 140, 2.2, 20], [180, 122, 2.2, 0], [66, 250, 1.9, -66], [294, 250, 1.9, 66]].map((a) => carrot(...a)).join('')}
  <circle cx="180" cy="180" r="164" fill="none" stroke="#3A1F0C" stroke-width="22" opacity=".35"/>
  ${bunny(180, 326, 1.18)}
  ${rim}<path d="M66 318Q180 372 294 318L330 360H30Z" fill="#3A1F0C" opacity=".38"/></g>`;

// 菜地：SOIL_Y 是土面的高度，三个坑在 x = 76、180、284，见 ui/app_garden.c
const hole = (x) => `<ellipse cx="${x}" cy="230" rx="50" ry="13" fill="${SOIL_DARK}"/>`;
const bgGarden = `<defs>${lin('s', '#9ADBF2', '#E9F7EE')}${lin('h', '#A9DA6B', '#7CBF4E')}${lin('d', SOIL, '#7D4C28')}</defs><rect width="360" height="360" fill="url(#s)"/>
  <circle cx="292" cy="66" r="26" fill="#FFF0B8"/>${cloud(34, 96, 0.85, '#fff')}${cloud(258, 130, 0.6, '#F7FDFF')}
  <path d="M0 168Q80 128 170 152T360 140V260H0Z" fill="#BFE58C"/><path d="M0 192Q110 158 210 180T360 172V270H0Z" fill="url(#h)"/>
  <path d="M0 226Q90 208 180 214T360 224V360H0Z" fill="url(#d)"/><path d="M0 226Q90 208 180 214T360 224" fill="none" stroke="${SOIL_LIGHT}" stroke-width="7"/>
  <g fill="${SOIL_LIGHT}" opacity=".55"><ellipse cx="38" cy="286" rx="13" ry="5"/><ellipse cx="318" cy="290" rx="15" ry="5"/><ellipse cx="98" cy="318" rx="12" ry="5"/><ellipse cx="262" cy="324" rx="13" ry="5"/><ellipse cx="128" cy="288" rx="8" ry="4"/><ellipse cx="236" cy="290" rx="8" ry="4"/></g>
  ${hole(76)}${hole(180)}${hole(284)}`;

// 坑前面的小土堆，盖住胡萝卜还埋着的部分
const mound = `<path d="M2 44Q4 22 18 18Q34 26 58 27Q82 26 98 18Q112 22 114 44Z" fill="${SOIL}"/><path d="M4 32Q8 20 18 18Q34 26 58 27Q82 26 98 18Q108 20 112 32" fill="none" stroke="${SOIL_LIGHT}" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/><path d="M2 44Q3 36 8 32Q58 42 108 32Q113 36 114 44Z" fill="#8A5530" opacity=".7"/>`;

// 小地鼠：头顶着胡萝卜叶子冒出来
const mole = `<g transform="translate(50 52) scale(1.25)"><path d="M-2 -14C-18 -20 -22 -32 -18 -40C-8 -38 0 -28 0 -14Z" fill="#3F7F32"/><path d="M2 -14C18 -20 22 -32 18 -40C8 -38 0 -28 0 -14Z" fill="#5FA544"/><path d="M0 -12C-9 -24 -7 -38 0 -44C7 -38 9 -24 0 -12Z" fill="#8CC95C"/></g>
  <path d="M50 34C80 34 92 60 92 92V130H8V92C8 60 20 34 50 34Z" fill="#7B5B4C"/><path d="M92 92V130H64C80 116 86 84 76 46Q92 62 92 92Z" fill="#5F4438"/>
  <ellipse cx="50" cy="88" rx="25" ry="19" fill="#E8CDB6"/><ellipse cx="50" cy="78" rx="10" ry="7.5" fill="${PINK}"/><path d="M50 86V93M40 95Q50 104 60 95" fill="none" stroke="${C.ink}" stroke-width="3.5" stroke-linecap="round"/>
  <circle cx="30" cy="66" r="6.5" fill="${C.ink}"/><circle cx="70" cy="66" r="6.5" fill="${C.ink}"/><circle cx="28" cy="63.5" r="2.2" fill="#fff"/><circle cx="68" cy="63.5" r="2.2" fill="#fff"/><ellipse cx="19" cy="80" rx="7" ry="5" fill="#FF8F86" opacity=".6"/><ellipse cx="81" cy="80" rx="7" ry="5" fill="#FF8F86" opacity=".6"/>
  <g fill="#F2B8A2"><ellipse cx="14" cy="116" rx="13" ry="9"/><ellipse cx="86" cy="116" rx="13" ry="9"/></g><path d="M8 112V120M14 111V121M20 112V120M80 112V120M86 111V121M92 112V120" stroke="#D08E78" stroke-width="2.5" stroke-linecap="round"/>`;

export const garden = [
  ['home_basket', FULL, FULL, 0, homeBasket],
  ['bg_garden', FULL, FULL, 0, bgGarden],
  ['carrot_big', 96, 172, 1, carrot(48, 96, 2.12)],
  ['mole', 100, 130, 1, mole],
  ['mound', 116, 44, 1, mound],
];
