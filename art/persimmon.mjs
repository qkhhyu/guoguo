// 小柿子。角色要用哪些图，见 ui/theme.c。
import { C, lin, rad, calyx, face } from './palette.mjs';

const FULL = 360;
const disc = (fill) => `<rect width="360" height="360" fill="#000"/><circle cx="180" cy="180" r="180" fill="${fill}"/>`;

const friendBody = `<defs>${rad('b', [[0, '#FFBE6B'], [0.42, '#FA9238'], [0.8, C.persimmon], [1, C.persimmonShade]], 0.36, 0.3, 0.8)}</defs>${disc('url(#b)')}
  <g fill="none" stroke="${C.persimmonShade}" stroke-width="6" stroke-linecap="round" opacity=".16">
    <path d="M128 78C100 98 84 124 78 152"/><path d="M232 78C260 98 276 124 282 152"/></g>
  <path d="M180 360A180 180 0 0 0 358 204C330 292 250 330 150 330C110 330 74 318 46 300A180 180 0 0 0 180 360Z" fill="${C.persimmonShade}" opacity=".45"/>
  <path d="M76 58Q96 92 134 84Q180 122 226 84Q264 92 284 58Q180 20 76 58Z" fill="${C.persimmonDeep}" opacity=".2"/>
  <path d="M34 172C36 120 62 78 100 54" fill="none" stroke="#FFE3B0" stroke-width="14" stroke-linecap="round" opacity=".7"/>
  <circle cx="33" cy="200" r="7" fill="#FFE3B0" opacity=".7"/>`;

// 晚安时间的小柿子：月光从左上照下来
const friendNight = `<defs>${rad('b', [[0, '#CC7C48'], [0.4, '#A35234'], [0.78, '#6B3138'], [1, '#371D3E']], 0.34, 0.28, 0.85)}</defs>${disc('url(#b)')}
  <path d="M180 360A180 180 0 0 0 358 204C330 292 250 330 150 330C110 330 74 318 46 300A180 180 0 0 0 180 360Z" fill="#2A1638" opacity=".45"/>
  <path d="M34 172C36 120 62 78 100 54" fill="none" stroke="#D9CCF2" stroke-width="12" stroke-linecap="round" opacity=".45"/><circle cx="33" cy="200" r="6" fill="#D9CCF2" opacity=".45"/>`;

// 叶子就是小柿子的耳朵：听的时候竖起来，困的时候垂下去
const leafSet = (l, r, front) => `<g transform="translate(0 16)">
  <path d="${l}" fill="${C.leafDark}"/><path d="${r}" fill="${C.leafDark}"/>
  <path d="${front}" fill="${C.leaf}"/>
  <path d="M120 20C86 26 66 46 72 70C84 84 100 86 114 96C102 68 106 42 120 20Z" fill="${C.leafLight}"/>
  <path d="M120 34V82" stroke="${C.leafDark}" stroke-width="3.5" stroke-linecap="round" opacity=".5"/>
  <path d="M113 -12q7 -4 14 0l-2 40q-5 4 -10 0Z" fill="${C.woodDark}"/></g>`;
const front = 'M120 20C86 26 66 46 72 70C86 86 108 84 120 98C132 84 154 86 168 70C174 46 154 26 120 20Z';
const leafNormal = leafSet('M122 24C98 2 50 6 22 44C46 70 92 66 120 40Z', 'M118 24C142 2 190 6 218 44C194 70 148 66 120 40Z', front);
const leafPerk = leafSet('M124 32C108 0 66 -14 18 6C26 44 74 66 120 46Z', 'M116 32C132 0 174 -14 222 6C214 44 166 66 120 46Z', front);
const leafDroop = leafSet('M122 22C92 10 46 34 34 92C66 100 104 76 122 40Z', 'M118 22C148 10 194 34 206 92C174 100 136 76 118 40Z', front);

const peekBody = `<defs>${rad('b', [[0, '#FFBE6B'], [0.45, '#FA9238'], [1, C.persimmon]], 0.4, 0.2, 0.8)}</defs>
  <ellipse cx="150" cy="172" rx="148" ry="142" fill="url(#b)"/><path d="M52 74Q74 104 106 94Q150 130 194 94Q226 104 248 74Q150 34 52 74Z" fill="${C.persimmonDeep}" opacity=".18"/>
  <path d="M28 142C34 104 58 76 86 62" fill="none" stroke="#FFE3B0" stroke-width="11" stroke-linecap="round" opacity=".7"/>`;

const homeButton = `<defs>${lin('b', '#FFA94E', C.persimmon)}</defs><ellipse cx="66" cy="70" rx="62" ry="54" fill="#fff"/><ellipse cx="66" cy="72" rx="55" ry="50" fill="url(#b)"/>
  ${calyx(66, 24, 0.4)}<ellipse cx="38" cy="53" rx="5.5" ry="7" fill="${C.ink}"/><ellipse cx="94" cy="53" rx="5.5" ry="7" fill="${C.ink}"/><circle cx="36" cy="50" r="2" fill="#fff"/><circle cx="92" cy="50" r="2" fill="#fff"/>`;
const mini = `<ellipse cx="62" cy="76" rx="60" ry="54" fill="${C.persimmon}"/><path d="M62 130A60 54 0 0 0 121 62C110 98 78 118 30 118A60 54 0 0 0 62 130Z" fill="${C.persimmonShade}" opacity=".6"/>
  ${calyx(62, 28, 0.5)}${face(62, 78, 0.9)}`;
const cheek = `<defs>${rad('k', [[0, '#FF5F3F', 0.8], [0.55, '#FF5F3F', 0.6], [1, '#FF5F3F', 0]], 0.5, 0.5, 0.5)}</defs><ellipse cx="30" cy="20" rx="30" ry="20" fill="url(#k)"/>`;

export const persimmon = [
  ['persimmon_body', FULL, FULL, 0, friendBody],
  ['persimmon_night', FULL, FULL, 0, friendNight],
  ['persimmon_peek', 300, 190, 1, peekBody],
  ['persimmon_leaf', 240, 116, 1, leafNormal],
  ['persimmon_leaf_up', 240, 116, 1, leafPerk],
  ['persimmon_leaf_down', 240, 116, 1, leafDroop],
  ['persimmon_cheek', 60, 40, 1, cheek],
  ['persimmon_button', 132, 72, 1, homeButton],
  ['persimmon_mini', 124, 132, 1, mini],
  ['persimmon_pick', 96, 102, 1, `<g transform="translate(4 4) scale(0.71)">${mini}</g>`],
];
