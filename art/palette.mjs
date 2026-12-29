// 全部插画共用的颜色和画法。改这里，整套画风一起变。
export const C = {
  ink: '#3A1D10', cream: '#FFF1D6',
  persimmon: '#F5822A', persimmonLight: '#FFB056', persimmonShade: '#DB611B', persimmonDeep: '#A8420F',
  leaf: '#5E8C3A', leafLight: '#8DB954', leafDark: '#3C6529',
  night: '#24316E', nightLight: '#3C4E9C', nightDark: '#141C48',
  moon: '#FFE39A', moonShade: '#F2BF5A',
  red: '#E5483A', redDark: '#A92A2B', yellow: '#FFC83D', blue: '#3A9FD8', green: '#58B368',
  sea: '#2C9DB4', seaDark: '#17677F', seaLight: '#7BD3D1', sand: '#F8DCA4', sandShade: '#E9BE78',
  gold: '#F4B942', wood: '#C98647', woodDark: '#8F5629',
  graphite: '#2B2F3A', steel: '#8F98A8',
};

export const lin = (id, a, b, x2 = 0, y2 = 1) =>
  `<linearGradient id="${id}" x1="0" y1="0" x2="${x2}" y2="${y2}"><stop offset="0" stop-color="${a}"/><stop offset="1" stop-color="${b}"/></linearGradient>`;
export const rad = (id, stops, cx = 0.38, cy = 0.32, r = 0.75) =>
  `<radialGradient id="${id}" cx="${cx}" cy="${cy}" r="${r}">${stops.map(([o, c, a]) =>
    `<stop offset="${o}" stop-color="${c}"${a === undefined ? '' : ` stop-opacity="${a}"`}/>`).join('')}</radialGradient>`;
export const star = (x, y, r, fill, rot = 0) => {
  const p = [];
  for (let i = 0; i < 10; i++) {
    const a = (i * 36 - 90 + rot) * Math.PI / 180, q = i % 2 ? r * 0.52 : r;
    p.push(`${(x + q * Math.cos(a)).toFixed(1)},${(y + q * Math.sin(a)).toFixed(1)}`);
  }
  return `<polygon points="${p.join(' ')}" fill="${fill}" stroke="${fill}" stroke-width="${r * 0.3}" stroke-linejoin="round"/>`;
};
export const cloud = (x, y, s, fill) =>
  `<g transform="translate(${x} ${y}) scale(${s})" fill="${fill}"><circle cx="0" cy="0" r="22"/><circle cx="28" cy="-12" r="28"/><circle cx="62" cy="-2" r="24"/><rect x="-22" y="-2" width="108" height="24" rx="12"/></g>`;

// 小柿子的脸，用在故事封面、照片等静态画面里（会动的脸由 ui/friend.c 画）
export const face = (x, y, s, { mood = 'happy', cheeks = '#FF6A45' } = {}) => {
  const eye = (cx) => mood === 'sleep'
    ? `<path d="M${cx - 9} 0q9 9 18 0" fill="none" stroke="${C.ink}" stroke-width="4.5" stroke-linecap="round"/>`
    : `<ellipse cx="${cx}" cy="0" rx="8" ry="10.5" fill="${C.ink}"/><circle cx="${cx - 2.5}" cy="-4" r="3" fill="#fff"/>`;
  return `<g transform="translate(${x} ${y}) scale(${s})">${eye(-24)}${eye(24)}
    <ellipse cx="-39" cy="14" rx="9" ry="6" fill="${cheeks}" opacity=".6"/><ellipse cx="39" cy="14" rx="9" ry="6" fill="${cheeks}" opacity=".6"/>
    <path d="M-9 11q9 10 18 0" fill="none" stroke="${C.ink}" stroke-width="4" stroke-linecap="round"/></g>`;
};
export const calyx = (x, y, s) => `<g transform="translate(${x} ${y}) scale(${s})">
  <path d="M0 0C-26 -20 -66 -14 -88 20C-66 40 -30 34 0 8Z" fill="${C.leafDark}"/><path d="M0 0C26 -20 66 -14 88 20C66 40 30 34 0 8Z" fill="${C.leafDark}"/>
  <path d="M0 -4C-34 2 -54 22 -48 46C-34 62 -12 60 0 74C12 60 34 62 48 46C54 22 34 2 0 -4Z" fill="${C.leaf}"/><path d="M0 -4C-34 2 -54 22 -48 46C-36 60 -20 62 -6 72C-18 44 -14 18 0 -4Z" fill="${C.leafLight}"/>
  <rect x="-7" y="-22" width="14" height="24" rx="6" fill="${C.woodDark}"/></g>`;
