// 界面美术：桌面的圆东西、按钮和小道具。小伙伴在 strawberry.mjs、cat.mjs 和 bunny.mjs。
// 每一项：[名字, 宽, 高, 是否带透明, SVG 内容]。整屏图 360×360 不带透明，绘制最快。
import { C, lin, rad, star, cloud } from './palette.mjs';
import { strawberry } from './strawberry.mjs';
import { catFriend } from './cat.mjs';
import { bunny, bunnyFriend, carrot, carrotGhost } from './bunny.mjs';
import { garden } from './garden.mjs';
import { stars } from './stars.mjs';
import { parent } from './parent.mjs';

const FULL = 360;
const disc = (fill) => `<rect width="360" height="360" fill="#000"/><circle cx="180" cy="180" r="180" fill="${fill}"/>`;

// 球面经线：让皮球的彩条看起来是鼓起来的
function ballSegments(colors) {
  const tilt = 0.62, roll = -0.5, R = 182, n = colors.length;
  const pt = (lon, lat) => {
    let x = Math.cos(lat) * Math.sin(lon), y = Math.sin(lat), z = Math.cos(lat) * Math.cos(lon);
    [y, z] = [y * Math.cos(Math.PI / 2 - tilt) - z * Math.sin(Math.PI / 2 - tilt), y * Math.sin(Math.PI / 2 - tilt) + z * Math.cos(Math.PI / 2 - tilt)];
    [x, y] = [x * Math.cos(roll) - y * Math.sin(roll), x * Math.sin(roll) + y * Math.cos(roll)];
    return [180 + R * x, 180 - R * y, z];
  };
  let out = '';
  for (let i = 0; i < n; i++) for (let k = 0; k < 24; k++) {
    const la = Math.PI / 2 - k * Math.PI / 24, lb = la - Math.PI / 24 - 0.012;
    const a = i * 2 * Math.PI / n, b = a + 2 * Math.PI / n;
    const q = [];
    for (let s = 0; s <= 6; s++) q.push(pt(a + (b - a) * s / 6, la));
    for (let s = 6; s >= 0; s--) q.push(pt(a + (b - a) * s / 6, lb));
    if (q.reduce((m, p) => m + p[2], 0) / q.length < -0.05) continue;
    out += `<polygon points="${q.map(p => p[0].toFixed(1) + ',' + p[1].toFixed(1)).join(' ')}" fill="${colors[i]}" stroke="${colors[i]}" stroke-width=".7"/>`;
  }
  const cap = pt(0, Math.PI / 2);
  return out + `<ellipse cx="${cap[0]}" cy="${cap[1]}" rx="34" ry="30" transform="rotate(-30 ${cap[0]} ${cap[1]})" fill="${C.cream}"/>`;
}

const homeMoon = `<defs>${rad('n', [[0, C.nightLight], [1, C.nightDark]], 0.5, 0.45, 0.6)}${rad('m', [[0, '#FFF3C4'], [0.6, C.moon], [1, C.moonShade]], 0.36, 0.3, 0.8)}</defs>${disc('url(#n)')}
  ${star(62, 70, 9, '#FFE9B0', 10)}${star(312, 118, 7, '#FFE9B0', -8)}${star(290, 58, 5, '#C9D3FF')}${star(34, 172, 5, '#C9D3FF')}${star(118, 28, 4.5, '#C9D3FF')}
  <circle cx="184" cy="176" r="128" fill="url(#m)"/>
  <path d="M184 304A128 128 0 0 0 296 114C304 200 244 268 150 280A128 128 0 0 0 184 304Z" fill="${C.moonShade}" opacity=".6"/>
  <g fill="${C.moonShade}" opacity=".55"><circle cx="126" cy="104" r="15"/><circle cx="252" cy="122" r="21"/><circle cx="216" cy="78" r="8"/><circle cx="104" cy="226" r="9"/></g>
  <g fill="none" stroke="#8A5A1E" stroke-width="8" stroke-linecap="round"><path d="M122 172q17 16 34 0"/><path d="M208 172q17 16 34 0"/><path d="M168 204q14 13 28 0"/></g>
  <ellipse cx="112" cy="202" rx="16" ry="10" fill="#F59A6A" opacity=".65"/><ellipse cx="254" cy="202" rx="16" ry="10" fill="#F59A6A" opacity=".65"/>
  ${cloud(52, 300, 1.35, '#8E9FE0')}${cloud(196, 318, 1.5, '#B9C5F4')}${cloud(-6, 338, 1.4, '#DCE3FF')}${bunny(286, 294, 0.72)}`;

const homeBall = `<defs>${rad('s', [[0, '#fff', 0.55], [0.3, '#fff', 0], [0.68, '#5B1A10', 0], [1, '#5B1A10', 0.5]], 0.36, 0.3, 0.86)}</defs>${disc(C.cream)}
  <clipPath id="c"><circle cx="180" cy="180" r="180"/></clipPath><g clip-path="url(#c)">${ballSegments([C.red, C.cream, C.blue, C.cream, C.yellow, C.cream, C.green, C.cream])}<circle cx="180" cy="180" r="180" fill="url(#s)"/></g>
  <path d="M52 118C66 88 86 66 112 50" fill="none" stroke="#fff" stroke-width="15" stroke-linecap="round" opacity=".85"/><circle cx="42" cy="146" r="8" fill="#fff" opacity=".85"/>`;

// 相册镜头圈：中间是空的，露出孩子自己的最新照片
const lensRing = `<defs>${lin('g', '#4A5162', '#1E2129', 0.7)}${lin('o', '#FFA65A', '#D95F1A', 0.6)}</defs>
  <path fill-rule="evenodd" d="M0 0H360V360H0ZM180 0A180 180 0 1 0 180 360A180 180 0 1 0 180 0Z" fill="#000"/>
  <path fill-rule="evenodd" d="M180 0A180 180 0 1 0 180 360A180 180 0 1 0 180 0ZM180 66A114 114 0 1 1 180 294A114 114 0 1 1 180 66Z" fill="url(#g)"/>
  <g stroke="#171A21" stroke-width="5" stroke-linecap="round">${Array.from({ length: 40 }, (_, i) => { const a = i * Math.PI / 20; return `<path d="M${(180 + 160 * Math.cos(a)).toFixed(1)} ${(180 + 160 * Math.sin(a)).toFixed(1)}L${(180 + 173 * Math.cos(a)).toFixed(1)} ${(180 + 173 * Math.sin(a)).toFixed(1)}"/>`; }).join('')}</g>
  <circle cx="180" cy="180" r="143" fill="none" stroke="url(#o)" stroke-width="13"/>
  <circle cx="180" cy="180" r="121" fill="none" stroke="#12141A" stroke-width="15"/>
  <path d="M94 126A102 102 0 0 1 148 83" fill="none" stroke="#fff" stroke-width="13" stroke-linecap="round" opacity=".75"/><circle cx="84" cy="152" r="7" fill="#fff" opacity=".75"/>
  <path d="M272 226A102 102 0 0 1 232 268" fill="none" stroke="#fff" stroke-width="7" stroke-linecap="round" opacity=".4"/>`;

const folds = (x0, x1, n, flip) => Array.from({ length: n }, (_, i) => {
  const w = (x1 - x0) / n, x = x0 + i * w;
  return `<rect x="${x}" y="0" width="${w + 1}" height="360" fill="url(#${flip ? 'fr' : 'fl'})"/>`;
}).join('');
const curtainDefs = `<linearGradient id="fl" x1="0" x2="1"><stop offset="0" stop-color="#8C1D29"/><stop offset=".45" stop-color="#D23A41"/><stop offset=".7" stop-color="#E4575A"/><stop offset="1" stop-color="#8C1D29"/></linearGradient>
  <linearGradient id="fr" x1="1" x2="0"><stop offset="0" stop-color="#8C1D29"/><stop offset=".45" stop-color="#D23A41"/><stop offset=".7" stop-color="#E4575A"/><stop offset="1" stop-color="#8C1D29"/></linearGradient>`;
const valance = `<g>${Array.from({ length: 6 }, (_, i) => `<path d="M${i * 60 - 2} 0V52Q${i * 60 + 30} 96 ${i * 60 + 62} 52V0Z" fill="${i % 2 ? '#C6323A' : '#B22A34'}"/><path d="M${i * 60 - 2} 52Q${i * 60 + 30} 96 ${i * 60 + 62} 52" fill="none" stroke="${C.gold}" stroke-width="7"/>`).join('')}</g>`;
const curtain = (flip) => `<defs>${curtainDefs}</defs>${folds(0, 184, 4, flip)}<rect x="${flip ? 0 : 175}" width="9" height="360" fill="${C.gold}"/>`;
const homeStage = `<defs>${curtainDefs}${rad('g', [[0, '#FFF0B8'], [0.5, '#FFB84D'], [1, '#7A2A1E']], 0.5, 0.6, 0.6)}</defs>${disc('#7A2A1E')}
  <clipPath id="c"><circle cx="180" cy="180" r="180"/></clipPath><g clip-path="url(#c)">
  <rect width="360" height="360" fill="url(#g)"/><rect y="282" width="360" height="80" fill="${C.wood}"/><path d="M0 282H360" stroke="${C.woodDark}" stroke-width="6"/>
  <g stroke="${C.woodDark}" stroke-width="3" opacity=".6"><path d="M120 284L84 360M180 284V360M240 284L276 360"/></g>
  <ellipse cx="180" cy="300" rx="60" ry="11" fill="${C.woodDark}" opacity=".6"/>
  <path d="M0 0H122C128 110 104 220 62 284Q30 320 0 330Z" fill="#8C1D29"/><path d="M360 0H238C232 110 256 220 298 284Q330 320 360 330Z" fill="#8C1D29"/>
  <path d="M0 0H98C104 100 84 200 44 270Q22 300 0 308Z" fill="#C9343C"/><path d="M360 0H262C256 100 276 200 316 270Q338 300 360 308Z" fill="#C9343C"/>
  <path d="M0 0H58C64 90 52 180 20 240L0 262Z" fill="#E4575A"/><path d="M360 0H302C296 90 308 180 340 240L360 262Z" fill="#E4575A"/>
  ${valance}</g>`;

const bubble = (base, dark) => `<defs>${rad('b', [[0, '#fff', 0.95], [0.22, base, 0.72], [0.72, base, 0.8], [1, dark, 0.95]], 0.36, 0.3, 0.75)}</defs>
  <circle cx="50" cy="50" r="47" fill="url(#b)"/><circle cx="50" cy="50" r="46" fill="none" stroke="${dark}" stroke-width="3" opacity=".55"/>
  <path d="M20 40C24 28 32 21 42 17" fill="none" stroke="#fff" stroke-width="7" stroke-linecap="round"/><circle cx="17" cy="53" r="4" fill="#fff"/>
  <path d="M80 62C76 72 70 78 62 82" fill="none" stroke="#fff" stroke-width="4" stroke-linecap="round" opacity=".6"/>`;

const beach = `<defs>${lin('s', '#8FD6EE', '#E6F6EC')}${lin('w', '#4CBFCB', C.sea)}</defs><rect width="360" height="360" fill="url(#s)"/>
  <circle cx="258" cy="84" r="34" fill="#FFF0B8"/>${cloud(46, 108, 0.95, '#fff')}${cloud(236, 158, 0.7, '#F7FDFF')}
  <path d="M0 226Q60 210 120 222T250 218T360 224V360H0Z" fill="url(#w)"/><path d="M0 252Q70 238 150 250T360 244" fill="none" stroke="#BDEBE6" stroke-width="5" stroke-linecap="round" opacity=".8"/>
  <path d="M0 300Q90 268 190 288T360 280V360H0Z" fill="${C.sand}"/><path d="M0 300Q90 268 190 288T360 280" fill="none" stroke="#FFF7E2" stroke-width="8"/>
  <path d="M90 360Q180 318 280 340L300 360Z" fill="${C.sandShade}" opacity=".6"/>`;

const nightSky = `<defs>${lin('n', C.nightDark, C.night)}</defs><rect width="360" height="360" fill="${C.night}"/>
  ${star(104, 40, 6.5, '#FFE9B0', 12)}${star(322, 128, 4, '#C9D3FF')}${star(300, 82, 5, '#C9D3FF')}${star(262, 40, 5.5, '#FFE9B0', -10)}${star(180, 26, 4, '#C9D3FF')}
  ${cloud(38, 306, 1.4, '#3F51A0')}${cloud(214, 312, 1.5, '#5468BC')}<path d="M0 330Q90 300 180 322T360 314V360H0Z" fill="#7687D2"/>`;
const moonDisc = `<defs>${rad('m', [[0, '#FFF6D2'], [0.6, C.moon], [1, C.moonShade]], 0.36, 0.3, 0.8)}</defs><circle cx="96" cy="96" r="95" fill="url(#m)"/>
  <g fill="${C.moonShade}" opacity=".55"><circle cx="56" cy="44" r="11"/><circle cx="146" cy="58" r="15"/><circle cx="118" cy="26" r="6"/><circle cx="42" cy="136" r="7"/></g>
  <g fill="none" stroke="#8A5A1E" stroke-width="6.5" stroke-linecap="round"><path d="M50 94q13 12 26 0"/><path d="M116 94q13 12 26 0"/><path d="M86 118q10 10 20 0"/></g>
  <ellipse cx="44" cy="116" rx="12" ry="7.5" fill="#F59A6A" opacity=".65"/><ellipse cx="148" cy="116" rx="12" ry="7.5" fill="#F59A6A" opacity=".65"/>`;

const play = `<circle cx="60" cy="60" r="58" fill="#fff" opacity=".94"/><path d="M48 36L86 60L48 84Z" fill="${C.orange}" stroke="${C.orange}" stroke-width="12" stroke-linejoin="round"/>`;
const heart = `<path d="M24 42C-8 20 8 0 24 13C40 0 56 20 24 42Z" fill="#FF5A6E"/><path d="M11 16Q13 10 19 10" fill="none" stroke="#fff" stroke-width="3.5" stroke-linecap="round" opacity=".8"/>`;

// 小白板的小尖角：指着小伙伴的嘴。底边盖住白板的白框，和 ui/bubble.c 的颜色一样
const tail = `<path d="M9 24V20Q9 10 3 4Q21 7 34 20V24Z" fill="#FFF8EA"/><path d="M0 20H9Q9 10 3 4Q21 7 34 20H44" fill="none" stroke="#fff" stroke-width="4" stroke-linejoin="round"/>`;

export const UI_ART = [
  ...strawberry, ...catFriend, ...bunnyFriend, ...garden, ...stars,
  ['home_moon', FULL, FULL, 0, homeMoon],
  ['home_ball', FULL, FULL, 0, homeBall],
  ['home_stage', FULL, FULL, 0, homeStage],
  ['lens_ring', FULL, FULL, 1, lensRing],
  ['bg_beach', FULL, FULL, 0, beach],
  ['bg_night', FULL, FULL, 0, nightSky],
  ['curtain_l', 184, FULL, 0, curtain(false)],
  ['curtain_r', 184, FULL, 0, curtain(true)],
  ['moon_disc', 192, 192, 1, moonDisc],
  ['bubble_red', 100, 100, 1, bubble('#F0574A', '#B42A2B')],
  ['bubble_yellow', 100, 100, 1, bubble('#FFC93C', '#CF8A12')],
  ['bubble_blue', 100, 100, 1, bubble('#3E9FE0', '#1C5FA6')],
  ['bubble_green', 100, 100, 1, bubble('#4FB862', '#24763A')],
  ...[['red', '#F0574A'], ['yellow', '#FFC93C'], ['blue', '#3E9FE0'], ['green', '#4FB862']].map(([n, c]) => [`want_${n}`, 92, 76, 1,
    `<path d="M22 2H70A20 20 0 0 1 90 22V40A20 20 0 0 1 70 60H56L46 74L36 60H22A20 20 0 0 1 2 40V22A20 20 0 0 1 22 2Z" fill="#fff"/><circle cx="46" cy="31" r="22" fill="${c}"/><path d="M32 27Q35 18 44 16" fill="none" stroke="#fff" stroke-width="5" stroke-linecap="round" opacity=".9"/>`]),
  ['btn_play', 120, 120, 1, play],
  ['star', 36, 36, 1, star(18, 19, 13, '#FFD24A')],
  ['carrot', 40, 40, 1, carrot(20, 22, 0.47, 24)],
  ['carrot_empty', 40, 40, 1, carrotGhost(20, 22, 0.47, 24)],
  ['bunny', 130, 196, 1, bunny(65, 184, 0.92)],
  ['heart', 48, 48, 1, heart],
  ['tail_up', 44, 24, 1, tail],
  ['tail_down', 44, 24, 1, `<g transform="matrix(1 0 0 -1 0 24)">${tail}</g>`],
  ...parent,
];
