// 家长设置里的小图标。大人看的，画得简单清楚；用色和孩子的界面是一家
import { C } from './palette.mjs';

const INK = '#5A3421', SKY = '#3A9FD8', SUN = '#F7A928', BERRY = '#F0414F';
const line = (d, color, w = 4.5) => `<path d="${d}" fill="none" stroke="${color}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round"/>`;

const sound = `<path d="M6 17.5H12L21 9.5V34.5L12 26.5H6Z" fill="${INK}" stroke="${INK}" stroke-width="4" stroke-linejoin="round"/>${line('M29 16q4.5 6 0 12M35 10.5q9.5 11.5 0 23', BERRY)}`;
const sun = `<circle cx="22" cy="22" r="8.5" fill="${SUN}"/>${Array.from({ length: 8 }, (_, i) => { const a = i * Math.PI / 4, p = (r) => `${(22 + r * Math.cos(a)).toFixed(1)} ${(22 + r * Math.sin(a)).toFixed(1)}`; return line(`M${p(14)}L${p(18.5)}`, SUN); }).join('')}`;
const clock = `<circle cx="22" cy="22" r="16.5" fill="#fff" stroke="${INK}" stroke-width="4.5"/>${line('M22 13V22.5L28.5 26.5', BERRY, 4.5)}`;
const friend = `<path d="M22 41C10 36 3 22 6 15C9 8 17 9 22 11C27 9 35 8 38 15C41 22 34 36 22 41Z" fill="${BERRY}"/><path d="M22 13C15 14 11 11 10 7C16 5 20 6 22 9C24 6 28 5 34 7C33 11 29 14 22 13Z" fill="${C.leaf}"/>
  <circle cx="15.5" cy="22" r="2.6" fill="${C.ink}"/><circle cx="28.5" cy="22" r="2.6" fill="${C.ink}"/>${line('M18.5 27.5q3.5 3.5 7 0', C.ink, 2.6)}`;
const wifi = `${line('M5 17.5q17-14.5 34 0', SKY, 5)}${line('M11.5 25q10.5-9 21 0', SKY, 5)}<circle cx="22" cy="34" r="4" fill="${SKY}"/>`;
const media = `<rect x="4" y="13" width="29" height="25" rx="6" fill="#fff" stroke="${INK}" stroke-width="4"/><path d="M8 34L15.5 24L21 30L24.5 26.5L30 34Z" fill="${C.green}"/><circle cx="25" cy="20.5" r="2.8" fill="${SUN}"/>
  <path d="M31 22V6L41 4V18" fill="none" stroke="${BERRY}" stroke-width="4" stroke-linejoin="round" stroke-linecap="round"/><ellipse cx="28" cy="22.5" rx="4.6" ry="3.8" fill="${BERRY}"/><ellipse cx="38" cy="18.5" rx="4.6" ry="3.8" fill="${BERRY}"/>`;
const about = `<circle cx="22" cy="22" r="16.5" fill="#fff" stroke="${INK}" stroke-width="4.5"/><circle cx="22" cy="14.6" r="2.9" fill="${BERRY}"/>${line('M22 21.5V29.5', BERRY, 5)}`;
// 快没电时挂在桌面顶上，白底才压得住各种画面
const lowBattery = `<rect x="1" y="1" width="62" height="34" rx="17" fill="#fff"/><rect x="13" y="10" width="33" height="16" rx="5" fill="none" stroke="${INK}" stroke-width="3.2"/><rect x="48.5" y="14.5" width="3.6" height="7" rx="1.8" fill="${INK}"/><rect x="17" y="14" width="7" height="8" rx="2" fill="${BERRY}"/>`;

export const parent = [
  ['icon_sound', 44, 44, 1, sound],
  ['icon_sun', 44, 44, 1, sun],
  ['icon_clock', 44, 44, 1, clock],
  ['icon_friend', 44, 44, 1, friend],
  ['icon_wifi', 44, 44, 1, wifi],
  ['icon_media', 44, 44, 1, media],
  ['icon_about', 44, 44, 1, about],
  ['low_battery', 64, 36, 1, lowBattery],
];
