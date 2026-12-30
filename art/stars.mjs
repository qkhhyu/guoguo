// “点星星”这一页：桌面上是一颗水晶球，点开是睡着的星星和爱心，全叫醒了就连成一幅画。
import { C, lin, rad, star, cloud } from './palette.mjs';
import { bunnyHead } from './bunny.mjs';
import { catHead } from './cat.mjs';

const FULL = 360, LINE = '#FFF3C4';
const disc = (fill) => `<rect width="360" height="360" fill="#000"/><circle cx="180" cy="180" r="180" fill="${fill}"/>`;

// 胖胖的圆角五角星，中心在 (0, 0)，角尖大约到 R
function puffy(R) {
  const v = Array.from({ length: 10 }, (_, i) => { const a = (i * 36 - 90) * Math.PI / 180, r = i % 2 ? R * 0.63 : R * 1.13; return [r * Math.cos(a), r * Math.sin(a)]; });
  const mix = (a, b, t) => `${(a[0] + (b[0] - a[0]) * t).toFixed(1)} ${(a[1] + (b[1] - a[1]) * t).toFixed(1)}`;
  return v.map((p, i) => { const a = v[(i + 9) % 10], b = v[(i + 1) % 10]; return `${i ? 'L' : 'M'}${mix(p, a, 0.46)}Q${mix(p, p, 0)} ${mix(p, b, 0.46)}`; }).join('') + 'Z';
}
const SHAPE = { star: puffy(40), heart: 'M0 38C-22 27 -43 9 -43 -11C-43 -28 -30 -37 -19 -37C-10 -37 -3 -32 0 -25C3 -32 10 -37 19 -37C30 -37 43 -28 43 -11C43 9 22 27 0 38Z' };
const COLOR = {      // 上、下、描边、腮红、光晕
  star: ['#FFF0A0', '#FFC22E', '#F0A21C', '#FF8A5C', '#FFF4E4'], heart: ['#FFA3B7', '#FF4F78', '#E03C66', '#FFD0D8', '#FFD6EE'],
  sleep: ['#A79CE0', '#7D70BF', '#5F529F', '#C58FD0'],
};
const defs = `<defs>${Object.entries(COLOR).map(([k, c]) => lin('w' + k, c[0], c[1]) + (c[4] ? rad('g' + k, [[0.5, c[4], 0.75], [0.74, c[4], 0.3], [1, c[4], 0]], 0.5, 0.5, 0.5) : '')).join('')}${lin('wcap', '#9FD8F5', '#6FAEE3')}</defs>`;

// 睡帽，扣在头顶
const cap = `<path d="M-19 -20C-14 -40 2 -52 19 -48C31 -45 37 -36 37 -27C28 -34 21 -33 18 -20Z" fill="url(#wcap)" stroke="#5B8FCB" stroke-width="2.4" stroke-linejoin="round"/>
  <path d="M-8 -37Q3 -31 11 -31M2 -45Q12 -41 20 -41" fill="none" stroke="#fff" stroke-width="3.4" stroke-linecap="round" opacity=".7"/>
  <path d="M-21 -20Q0 -28 20 -20" fill="none" stroke="#5B8FCB" stroke-width="10.5" stroke-linecap="round"/><path d="M-21 -20Q0 -28 20 -20" fill="none" stroke="#fff" stroke-width="7.5" stroke-linecap="round"/><circle cx="37" cy="-25" r="7" fill="#fff" stroke="#5B8FCB" stroke-width="2"/>`;

// 一颗星星或一个爱心。kind：star、heart；mood：sleep 睡着，awake 醒着，happy 笑
const EYE = { star: 5, heart: -2 };
const halo = (kind, x, y, s) => `<circle cx="${x}" cy="${y}" r="${58 * s}" fill="url(#g${kind})"/>`;
const twinkler = (kind, x, y, s, mood) => {
  const asleep = mood === 'sleep', c = COLOR[asleep ? 'sleep' : kind], y0 = EYE[kind], ink = asleep ? '#40356F' : C.ink;
  const eye = (cx) => mood === 'awake' ? `<ellipse cx="${cx}" cy="${y0}" rx="5.4" ry="7" fill="${ink}"/><circle cx="${cx - 1.6}" cy="${y0 - 2.8}" r="2.4" fill="#fff"/><circle cx="${cx + 1.8}" cy="${y0 + 3}" r="1.1" fill="#fff"/>`
    : `<path d="M${cx - 5.5} ${y0 + (asleep ? 0 : 2)}q5.5 ${asleep ? 6 : -8} 11 0" fill="none" stroke="${ink}" stroke-width="3" stroke-linecap="round"/>`;
  const mouth = mood === 'happy' ? `<path d="M-6 ${y0 + 6}Q0 ${y0 + 5} 6 ${y0 + 6}Q5 ${y0 + 15} 0 ${y0 + 15}Q-5 ${y0 + 15} -6 ${y0 + 6}Z" fill="${ink}"/><path d="M-3 ${y0 + 13}Q0 ${y0 + 9} 3 ${y0 + 13}Q0 ${y0 + 15.5} -3 ${y0 + 13}Z" fill="#FF7C8E"/>`
    : `<path d="M${asleep ? -2.5 : -4.5} ${y0 + 8}q${asleep ? 2.5 : 4.5} ${asleep ? 2.5 : 5} ${asleep ? 5 : 9} 0" fill="none" stroke="${ink}" stroke-width="2.6" stroke-linecap="round"/>`;
  return `<g transform="translate(${x} ${y}) scale(${s})">
    <path d="${SHAPE[kind]}" fill="url(#w${asleep ? 'sleep' : kind})" stroke="${c[2]}" stroke-width="2.6" stroke-linejoin="round"/>
    ${asleep ? '' : `<path d="${kind === 'star' ? 'M-12 -21Q-9 -28 -5 -33' : 'M-33 -12Q-32 -24 -22 -28'}" fill="none" stroke="#fff" stroke-width="5" stroke-linecap="round" opacity=".85"/>`}
    ${eye(-11)}${eye(11)}<ellipse cx="-20" cy="${y0 + 8}" rx="5.5" ry="3.8" fill="${c[3]}" opacity=".75"/><ellipse cx="20" cy="${y0 + 8}" rx="5.5" ry="3.8" fill="${c[3]}" opacity=".75"/>${mouth}${asleep ? cap : ''}</g>`;
};

const dots = [[92, 34, 3], [268, 30, 3.6], [22, 146, 3], [336, 150, 3], [180, 16, 2.6], [40, 214, 2.4], [326, 218, 2.6], [150, 60, 2], [214, 82, 2]].map(([x, y, r]) => `<circle cx="${x}" cy="${y}" r="${r}" fill="#FFE9F6" opacity=".7"/>`).join('');
const bgDream = `<defs><linearGradient id="sky" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#33206E"/><stop offset=".55" stop-color="#6A3FA6"/><stop offset="1" stop-color="#B463B4"/></linearGradient></defs><rect width="360" height="360" fill="url(#sky)"/>${dots}
  ${cloud(20, 316, 1.5, '#C77FC6')}${cloud(236, 318, 1.6, '#C77FC6')}${cloud(-14, 344, 1.6, '#F0B2D8')}${cloud(104, 352, 1.5, '#F0B2D8')}${cloud(250, 346, 1.6, '#F0B2D8')}`;

// 水晶球：里面是一颗星星抱着一个爱心，坐在云上
const homeGlobe = `${defs}<defs>${rad('i', [[0, '#A25BC6'], [0.55, '#6A3DA8'], [1, '#2C1A66']], 0.5, 0.55, 0.62)}${rad('gl', [[0.78, '#fff', 0], [0.93, '#BFE3FF', 0.28], [1, '#E8F6FF', 0.75]], 0.5, 0.535, 0.535)}<linearGradient id="cb" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#A65DB4" stop-opacity="0"/><stop offset=".75" stop-color="#A65DB4" stop-opacity=".85"/></linearGradient></defs>${disc('url(#i)')}
  <clipPath id="c"><circle cx="180" cy="180" r="180"/></clipPath><g clip-path="url(#c)">
  ${[[176, 38, 5.5, 0], [332, 122, 5, 6], [38, 196, 5, -6], [238, 46, 4, 0], [134, 70, 4, 0]].map(([x, y, r, a]) => star(x, y, r, '#FFE9B0', a)).join('')}
  ${cloud(20, 292, 1.5, '#C98AD6')}${cloud(238, 290, 1.5, '#C98AD6')}
  ${halo('heart', 254, 190, 1.75)}${halo('star', 118, 174, 2.05)}${twinkler('heart', 254, 192, 1.62, 'awake')}${twinkler('star', 118, 178, 1.92, 'happy')}
  ${cloud(-20, 322, 1.9, '#F9CDE8')}${cloud(272, 326, 1.8, '#F9CDE8')}${cloud(130, 324, 1.8, '#FFE0F2')}<rect y="286" width="360" height="74" fill="url(#cb)"/></g>
  <circle cx="180" cy="180" r="180" fill="url(#gl)"/>
  <path d="M40 130C54 92 80 62 114 44" fill="none" stroke="#fff" stroke-width="14" stroke-linecap="round" opacity=".8"/><circle cx="32" cy="158" r="7.5" fill="#fff" opacity=".8"/>`;

// ---------- 连出来的画 ----------
// 按整个屏幕的坐标画，外面一圈和连线一样的光边。星星睡觉的位置在 ui/app_stars.c，都在这圈边上
const PX = 30, PY = 24, PW = 300, PH = 226;
const shine = (d, inner) => `<g fill="none" stroke="${LINE}" stroke-linejoin="round"><path d="${d}" stroke-width="22" opacity=".22"/><path d="${d}" stroke-width="11"/></g>${inner}`;
const face = (x, y, s, gap = 40, cheeks = '#FFC2C6') => `<g transform="translate(${x} ${y}) scale(${s})">${[-gap, gap].map((cx) => `<ellipse cx="${cx}" cy="0" rx="13" ry="16" fill="${C.ink}"/><circle cx="${cx - 4}" cy="-6" r="5.5" fill="#fff"/><circle cx="${cx + 4.5}" cy="7" r="2.6" fill="#fff"/><ellipse cx="${cx * 1.5}" cy="20" rx="13" ry="8.5" fill="${cheeks}" opacity=".85"/>`).join('')}<path d="M-11 13q11 13 22 0" fill="none" stroke="${C.ink}" stroke-width="5" stroke-linecap="round"/></g>`;
const picture = (body) => `<g transform="translate(${-PX} ${-PY})">${body}</g>`;

const HEART = 'M180 236C118 202 50 172 50 116C50 78 82 56 114 56C144 56 170 74 180 104C190 74 216 56 246 56C278 56 310 78 310 116C310 172 242 202 180 236Z';
const heart = `<defs>${lin('h', '#FF93AB', '#FF4672')}</defs>${shine(HEART, `<path d="${HEART}" fill="url(#h)"/><path d="M70 122C70 96 88 76 112 74" fill="none" stroke="#fff" stroke-width="12" stroke-linecap="round" opacity=".7"/>${face(180, 138, 1.15, 38)}`)}`;

const FISH = 'M298 148C288 104 244 82 196 82C158 82 132 98 114 122C96 104 74 92 54 96C52 116 60 134 72 148C60 162 52 180 54 200C74 204 96 192 114 174C132 198 158 214 196 214C244 214 288 192 298 148Z';
const fish = `<defs>${lin('f', '#7FE0E6', '#2BA9CF')}<clipPath id="fc"><path d="${FISH}"/></clipPath></defs>${shine(FISH, `<path d="${FISH}" fill="url(#f)"/><g clip-path="url(#fc)"><path d="M176 70Q196 148 176 226H148Q168 148 148 70Z" fill="#FFB84D"/><path d="M118 80Q138 148 118 216H100V80Z" fill="#FFB84D"/></g>
  <path d="M60 116L88 134M60 180L88 162" stroke="#1C86AE" stroke-width="5" stroke-linecap="round" opacity=".6"/><path d="M210 170C190 160 172 172 168 190C184 200 204 192 210 170Z" fill="#FF9A3D" stroke="#E57C22" stroke-width="3" stroke-linejoin="round"/><path d="M196 174Q186 178 180 187" fill="none" stroke="#E57C22" stroke-width="3" stroke-linecap="round"/><path d="M206 98Q236 98 256 110" fill="none" stroke="#fff" stroke-width="9" stroke-linecap="round" opacity=".7"/>${face(240, 146, 0.86, 28, '#FF9FB0')}`)}`;

const CROWN = 'M54 112L128 150L180 52L232 150L306 112L272 224Q180 240 88 224Z';
const crown = `<defs>${lin('k', '#FFE27A', '#F5A81E')}</defs>${shine(CROWN, `<path d="${CROWN}" fill="url(#k)" stroke="#E8961A" stroke-width="4" stroke-linejoin="round"/><path d="M80 196Q180 213 280 196L272 224Q180 240 88 224Z" fill="#F0941C"/>
  <path d="M180 88L146 152" stroke="#FFF6CF" stroke-width="8" stroke-linecap="round" opacity=".8"/><g stroke="#fff" stroke-width="3"><circle cx="54" cy="112" r="13" fill="#4FB862"/><circle cx="180" cy="52" r="14" fill="#FF5A7E"/><circle cx="306" cy="112" r="13" fill="#3E9FE0"/></g>
  ${[[112, 212, '#3E9FE0'], [180, 218, '#FF5A7E'], [248, 212, '#4FB862']].map(([x, y, c]) => `<circle cx="${x}" cy="${y}" r="7.5" fill="${c}"/><circle cx="${x - 2.4}" cy="${y - 2.6}" r="2.3" fill="#fff"/>`).join('')}${face(180, 164, 0.95, 28, '#FF8F6B')}`)}`;

// 斜着的胡萝卜：叶子在右上，尖在左下。先竖着画好，再转过来
const LEAF = [[-34, '#3F9A3C'], [34, '#5FB548'], [0, '#9ADB66']].map(([r, c]) => [`M0 8C-22 -14 -20 -44 0 -64C20 -44 22 -14 0 8Z`, r, c]);
const ROOT = 'M-46 -34C-56 8 -28 78 -9 100Q0 109 9 100C28 78 56 8 46 -34C34 -56 -34 -56 -46 -34Z';
const carrot = `<defs>${lin('o', '#FFA64A', '#F6761C')}<clipPath id="oc"><path d="${ROOT}"/></clipPath></defs><g transform="translate(170 146) rotate(42) scale(1.16)">
  <g fill="none" stroke="${LINE}" stroke-linejoin="round">${[[19, 0.22], [9.5, 1]].map(([w, o]) => `<g stroke-width="${w}" opacity="${o}"><path d="${ROOT}"/>${LEAF.map(([d, r]) => `<path d="${d}" transform="translate(0 -46) rotate(${r})"/>`).join('')}</g>`).join('')}</g>
  ${LEAF.map(([d, r, c]) => `<path d="${d}" transform="translate(0 -46) rotate(${r})" fill="${c}"/>`).join('')}<path d="${ROOT}" fill="url(#o)"/>
  <g clip-path="url(#oc)"><path d="M56 -50C66 20 30 90 -4 112L30 116L80 0Z" fill="#E9631A" opacity=".55"/><path d="M-50 32Q-36 38 -24 35M46 40Q34 46 24 44M-34 66Q-22 70 -12 68" fill="none" stroke="#D95F12" stroke-width="6" stroke-linecap="round"/></g>
  <path d="M-36 -30Q-41 -18 -40 -4" fill="none" stroke="#FFE0BE" stroke-width="9" stroke-linecap="round"/><g transform="rotate(-20)">${face(0, -4, 0.78, 27, '#FFB59A')}</g></g>`;

// 小兔子和小猫就是平时那两个小伙伴
const glow = (id, body) => `<filter id="${id}" x="-20%" y="-20%" width="140%" height="140%"><feMorphology in="SourceAlpha" operator="erode" radius="2"/><feMorphology operator="dilate" radius="7"/><feGaussianBlur stdDeviation="1.4"/><feComponentTransfer result="e"><feFuncA type="linear" slope="3"/></feComponentTransfer><feFlood flood-color="${LINE}"/><feComposite in2="e" operator="in" result="edge"/><feGaussianBlur in="edge" stdDeviation="4.5" result="soft"/><feMerge><feMergeNode in="soft"/><feMergeNode in="edge"/><feMergeNode in="SourceGraphic"/></feMerge></filter><g filter="url(#${id})">${body}</g>`;
const bunny = glow('gb', bunnyHead(180, 160, 0.6, 20)), cat = glow('gc', catHead(180, 148, 0.7));

const spark = `<defs>${rad('s', [[0, '#FFF8E8', 1], [0.45, '#FFF0E4', 0.55], [1, '#FFF0E4', 0]], 0.5, 0.5, 0.5)}</defs><circle cx="22" cy="22" r="22" fill="url(#s)"/>${star(22, 23, 11, '#FFFBE6')}`;
const bitHeart = `<g transform="translate(13 13) scale(0.27)"><path d="${SHAPE.heart}" fill="#FF6E90" stroke="#FFD3DE" stroke-width="6"/></g>`;
const bitStar = star(13, 14, 9, '#FFDF6B');

export const stars = [
  ['home_globe', FULL, FULL, 0, homeGlobe],
  ['bg_dream', FULL, FULL, 0, bgDream],
  ...['star', 'heart'].flatMap((k) => ['sleep', 'awake', 'happy'].map((m) => [`${k}_${m}`, 100, 100, 1, defs + (m === 'sleep' ? '' : halo(k, 50, 50, 0.86)) + twinkler(k, 50, m === 'sleep' ? 56 : 52, 0.86, m)])),
  ['sky_heart', PW, PH, 1, picture(heart)],
  ['sky_bunny', PW, PH, 1, picture(bunny)],
  ['sky_carrot', PW, PH, 1, picture(carrot)],
  ['sky_cat', PW, PH, 1, picture(cat)],
  ['sky_fish', PW, PH, 1, picture(fish)],
  ['sky_crown', PW, PH, 1, picture(crown)],
  ['spark', 44, 44, 1, spark],
  ['bit_star', 26, 26, 1, bitStar],
  ['bit_heart', 26, 26, 1, bitHeart],
];
