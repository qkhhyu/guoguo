// 自带的内容：故事封面、照片和动画。没插存储卡也有得玩。标题和故事文字在 ui/builtin.c。
import { C, lin, rad, star, cloud } from './palette.mjs';
import { bunny } from './bunny.mjs';

const rabbit = `<defs>${lin('s', '#1B3A5E', '#3F7C8C')}${rad('g', [[0, '#FFE9A8', 0.95], [1, '#FFC65A', 0]], 0.5, 0.5, 0.5)}</defs><rect width="360" height="360" fill="url(#s)"/>
  ${star(70, 92, 6, '#FFE9B0')}${star(292, 74, 7, '#FFE9B0', 12)}${star(236, 34, 4.5, '#CDE6F2')}${star(112, 44, 4.5, '#CDE6F2')}
  <path d="M0 262Q96 196 200 240T360 226V360H0Z" fill="#23594F"/><path d="M0 300Q120 246 240 286T360 276V360H0Z" fill="#2F7A5A"/>
  <circle cx="268" cy="196" r="88" fill="url(#g)"/>
  <path d="M364 96C330 104 296 116 268 140" fill="none" stroke="${C.woodDark}" stroke-width="9" stroke-linecap="round"/><path d="M268 140V152" stroke="${C.woodDark}" stroke-width="4"/>
  <ellipse cx="268" cy="196" rx="36" ry="38" fill="#FFD45E"/><path d="M268 234A36 38 0 0 0 303 188C300 210 278 224 244 224Q254 234 268 234Z" fill="#F0A93A"/><rect x="254" y="152" width="28" height="9" rx="4" fill="${C.woodDark}"/><rect x="256" y="231" width="24" height="8" rx="4" fill="${C.woodDark}"/>
  ${bunny(130, 338, 1.42)}`;

const pig = `<defs>${lin('s', '#FFD98A', '#FFF0CF')}</defs><rect width="360" height="360" fill="url(#s)"/><circle cx="70" cy="86" r="30" fill="#FFF7DE"/>${cloud(224, 74, 0.9, '#fff')}
  <path d="M62 132L180 36L298 132Z" fill="#B53A32"/><path d="M180 36L298 132H240L150 60Z" fill="#8E2A28"/>
  <ellipse cx="180" cy="184" rx="92" ry="80" fill="#FFB3AC"/><path d="M106 128L96 84Q134 88 146 112Z" fill="#F58E8A"/><path d="M254 128L264 84Q226 88 214 112Z" fill="#F58E8A"/>
  <ellipse cx="180" cy="200" rx="34" ry="25" fill="#F58E8A"/><ellipse cx="168" cy="200" rx="6" ry="9" fill="#A9443F"/><ellipse cx="192" cy="200" rx="6" ry="9" fill="#A9443F"/>
  <circle cx="134" cy="172" r="10" fill="${C.ink}"/><circle cx="226" cy="172" r="10" fill="${C.ink}"/><circle cx="131" cy="168" r="3.5" fill="#fff"/><circle cx="223" cy="168" r="3.5" fill="#fff"/>
  <ellipse cx="112" cy="204" rx="14" ry="9" fill="#FF7F78" opacity=".6"/><ellipse cx="248" cy="204" rx="14" ry="9" fill="#FF7F78" opacity=".6"/>
  <rect y="246" width="360" height="114" fill="#D9713F"/><g fill="#C25A2E">${[0, 1, 2].map(r => Array.from({ length: 6 }, (_, i) => `<rect x="${i * 72 - (r % 2) * 36 + 3}" y="${250 + r * 38}" width="66" height="32" rx="6" fill="${(i + r) % 3 ? '#E38450' : '#C9602F'}"/>`).join('')).join('')}</g>
  <ellipse cx="120" cy="250" rx="24" ry="17" fill="#FFB3AC"/><ellipse cx="240" cy="250" rx="24" ry="17" fill="#FFB3AC"/>`;

const frog = `<defs>${lin('s', '#1E4F6B', '#4FA39A')}${lin('p', '#2B8C8A', '#14566B')}</defs><rect width="360" height="360" fill="url(#s)"/>
  ${star(74, 80, 7, '#FFE9B0', 8)}${star(284, 66, 9, '#FFE9B0', -10)}${star(184, 40, 6, '#DDF3EE')}${star(318, 132, 5, '#DDF3EE')}
  <rect y="216" width="360" height="144" fill="url(#p)"/><g stroke="#7ED0C4" stroke-width="5" stroke-linecap="round" opacity=".6"><path d="M24 244H84M280 262H346M40 318H90"/></g>
  <ellipse cx="180" cy="292" rx="128" ry="36" fill="#3F8E3C"/><path d="M180 292L306 276A128 36 0 0 1 292 310Z" fill="#14566B"/><ellipse cx="168" cy="286" rx="104" ry="24" fill="#5BAA4C"/>
  <ellipse cx="98" cy="262" rx="34" ry="24" fill="#4C9A3E"/><ellipse cx="262" cy="262" rx="34" ry="24" fill="#4C9A3E"/>
  <ellipse cx="180" cy="214" rx="94" ry="72" fill="#7CC455"/><ellipse cx="180" cy="242" rx="62" ry="42" fill="#D9EE9C"/>
  <circle cx="126" cy="140" r="34" fill="#7CC455"/><circle cx="234" cy="140" r="34" fill="#7CC455"/><circle cx="126" cy="138" r="23" fill="#fff"/><circle cx="234" cy="138" r="23" fill="#fff"/>
  <circle cx="130" cy="134" r="13" fill="${C.ink}"/><circle cx="230" cy="134" r="13" fill="${C.ink}"/><circle cx="126" cy="129" r="4.5" fill="#fff"/><circle cx="226" cy="129" r="4.5" fill="#fff"/>
  <ellipse cx="180" cy="206" rx="30" ry="20" fill="#8E2F2A"/><ellipse cx="180" cy="216" rx="18" ry="9" fill="#F47C73"/>
  <ellipse cx="108" cy="194" rx="14" ry="9" fill="#F5A25A" opacity=".7"/><ellipse cx="252" cy="194" rx="14" ry="9" fill="#F5A25A" opacity=".7"/>`;

// 照片和真照片一样是完整的一张。铺满圆屏时，横的左右各有 60 个点看不到，竖的上面 50 个点、下面 70 个点看不到。
// 看不到的地方藏了点小东西：按住 3 秒看整张，就找得到偷看的小老鼠、礼物盒和小螃蟹
const side = (body) => `<g transform="translate(60 0)">${body}</g>`;
const cat = `<defs>${lin('s', '#A8DDF0', '#E9F7F3')}</defs><rect width="480" height="360" fill="#F3C9A0"/>${side(`<rect x="58" y="30" width="244" height="214" rx="10" fill="#fff"/><rect x="72" y="44" width="216" height="188" fill="url(#s)"/>
  <circle cx="246" cy="86" r="24" fill="#FFE08A"/>${cloud(96, 102, 0.7, '#fff')}<path d="M72 196Q130 164 190 186T288 178V232H72Z" fill="#8CC56A"/><path d="M180 44V232M72 138H288" stroke="#fff" stroke-width="10"/>`)}
  <rect y="240" width="480" height="120" fill="#C98647"/><rect y="240" width="480" height="12" fill="#E5AA6B"/>
  ${side(`<path d="M262 292Q330 280 306 214" fill="none" stroke="#E98B3A" stroke-width="22" stroke-linecap="round"/><ellipse cx="190" cy="270" rx="88" ry="58" fill="#F59B45"/><ellipse cx="180" cy="292" rx="48" ry="34" fill="#FFF3DF"/>
  <path d="M112 142L106 82L156 112Z" fill="#F59B45"/><path d="M236 142L242 82L192 112Z" fill="#E07F2D"/><ellipse cx="174" cy="166" rx="78" ry="64" fill="#F59B45"/><ellipse cx="174" cy="190" rx="38" ry="26" fill="#FFF3DF"/>
  <g stroke="#D06E22" stroke-width="8" stroke-linecap="round"><path d="M174 106V126M152 110L156 128M196 110L192 128"/></g>
  <circle cx="142" cy="160" r="10" fill="${C.ink}"/><circle cx="206" cy="160" r="10" fill="${C.ink}"/><circle cx="139" cy="156" r="3.5" fill="#fff"/><circle cx="203" cy="156" r="3.5" fill="#fff"/>
  <path d="M168 180h12l-6 7Z" fill="#D9534F"/><path d="M162 194q6 7 12 0q6 7 12 0" fill="none" stroke="${C.ink}" stroke-width="4" stroke-linecap="round"/>`)}
  <g fill="#6FB04F"><path d="M38 236C4 214 2 178 16 160C38 172 46 206 38 236Z"/><path d="M38 236C32 200 44 164 66 154C80 180 68 218 38 236Z" fill="#8CC95C"/></g><path d="M12 234H66L60 288Q59 294 52 294H26Q19 294 18 288Z" fill="#D9713F"/><rect x="8" y="228" width="62" height="14" rx="6" fill="#E98B52"/>
  <path d="M462 304Q482 290 470 270" fill="none" stroke="#F2A9B4" stroke-width="6" stroke-linecap="round"/><ellipse cx="440" cy="300" rx="27" ry="24" fill="#B9BDCB"/><ellipse cx="438" cy="308" rx="15" ry="14" fill="#F1F2F7"/>
  <circle cx="420" cy="250" r="15" fill="#A5AABB"/><circle cx="420" cy="251" r="9" fill="#F2A9B4"/><circle cx="460" cy="250" r="15" fill="#A5AABB"/><circle cx="460" cy="251" r="9" fill="#F2A9B4"/><ellipse cx="440" cy="270" rx="27" ry="23" fill="#C6CAD6"/>
  <circle cx="430" cy="269" r="4.5" fill="${C.ink}"/><circle cx="450" cy="269" r="4.5" fill="${C.ink}"/><circle cx="428.5" cy="267" r="1.6" fill="#fff"/><circle cx="448.5" cy="267" r="1.6" fill="#fff"/><ellipse cx="440" cy="277" rx="4" ry="3" fill="#E9798B"/><ellipse cx="423" cy="278" rx="5" ry="3.5" fill="#F2A9B4" opacity=".8"/><ellipse cx="457" cy="278" rx="5" ry="3.5" fill="#F2A9B4" opacity=".8"/>
  <path d="M422 318L446 300L460 318Z" fill="#FFD45E"/><path d="M422 318H460V328H422Z" fill="#F0B63C"/><circle cx="440" cy="313" r="2.6" fill="#F0B63C"/>`;

const gift = (x, y, w, h, box, tie) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="5" fill="${box}"/><rect x="${x - 4}" y="${y - 6}" width="${w + 8}" height="15" rx="5" fill="${box}"/><rect x="${x - 4}" y="${y + 5}" width="${w + 8}" height="5" fill="#000" opacity=".1"/><rect x="${x + w / 2 - 5}" y="${y - 6}" width="10" height="${h + 6}" fill="${tie}"/>
  <path d="M${x + w / 2} ${y - 6}C${x + w / 2 - 26} ${y - 26} ${x + w / 2 - 26} ${y - 2} ${x + w / 2} ${y - 6}C${x + w / 2 + 26} ${y - 26} ${x + w / 2 + 26} ${y - 2} ${x + w / 2} ${y - 6}Z" fill="none" stroke="${tie}" stroke-width="6" stroke-linejoin="round"/>`;
const cake = `<defs>${rad('g', [[0, '#FFE9B8'], [1, '#F2A65A']], 0.5, 0.4, 0.62)}</defs><rect width="360" height="480" fill="url(#g)"/><rect y="372" width="360" height="108" fill="#F7C9C0"/><path d="M0 372H360V384Q345 398 330 384T300 384T270 384T240 384T210 384T180 384T150 384T120 384T90 384T60 384T30 384T0 384Z" fill="#fff"/>
  <path d="M-10 4Q90 34 180 12T370 4" fill="none" stroke="#fff" stroke-width="4"/>${[[14, 12, C.red, 8], [66, 21, C.yellow, 4], [120, 19, C.green, -6], [176, 11, C.blue, -8], [232, 5, C.red, -4], [288, 5, C.yellow, 2], [338, 5, C.green, 4]].map(([x, y, c, r]) => `<path d="M-15 0H15L0 30Z" transform="translate(${x} ${y}) rotate(${r})" fill="${c}" stroke="${c}" stroke-width="4" stroke-linejoin="round"/>`).join('')}
  <g transform="translate(0 50)"><g>${[['#E5483A', 60, 70], ['#3A9FD8', 304, 78], ['#58B368', 40, 168], ['#FFC83D', 322, 176]].map(([c, x, y]) => `<path d="M${x} ${y + 28}Q${x + 6} ${y + 60} ${x - 4} ${y + 92}" fill="none" stroke="#fff" stroke-width="3"/><ellipse cx="${x}" cy="${y}" rx="26" ry="31" fill="${c}"/><ellipse cx="${x - 9}" cy="${y - 11}" rx="6" ry="9" fill="#fff" opacity=".6"/>`).join('')}</g>
  <ellipse cx="180" cy="312" rx="138" ry="24" fill="#fff"/><ellipse cx="180" cy="306" rx="122" ry="17" fill="#E8D9C4"/>
  <rect x="82" y="216" width="196" height="88" rx="16" fill="#8A4B2A"/><path d="M82 232Q82 210 104 210H256Q278 210 278 232V250Q262 268 246 250Q230 270 212 250Q196 272 180 250Q162 270 146 250Q130 268 114 250Q98 266 82 250Z" fill="#FFF7EA"/>
  <rect x="116" y="152" width="128" height="62" rx="14" fill="#F58E8A"/><path d="M116 166Q116 146 134 146H226Q244 146 244 166V178Q230 192 218 178Q204 194 190 178Q176 194 162 178Q148 192 134 178Q124 188 116 178Z" fill="#fff"/>
  ${[146, 180, 214].map((x, i) => `<rect x="${x - 5}" y="106" width="10" height="42" rx="4" fill="${[C.blue, C.yellow, C.green][i]}"/><path d="M${x} 74Q${x + 13} 92 ${x} 104Q${x - 13} 92 ${x} 74Z" fill="#FF9A2E"/><path d="M${x} 86Q${x + 6} 95 ${x} 102Q${x - 6} 95 ${x} 86Z" fill="#FFF0B8"/>`).join('')}
  ${[104, 142, 180, 218, 256].map(x => `<circle cx="${x}" cy="284" r="8" fill="${C.red}"/>`).join('')}</g>
  ${gift(28, 420, 62, 46, C.blue, '#FFF7EA')}${gift(148, 432, 74, 38, C.green, C.yellow)}${gift(276, 416, 56, 50, C.red, '#FFF7EA')}`;

const sandcastle = `<defs>${lin('s', '#7CCBEA', '#D8F1F0')}</defs><rect width="480" height="360" fill="url(#s)"/>${side(`<circle cx="84" cy="80" r="32" fill="#FFF0B8"/>${cloud(214, 74, 0.85, '#fff')}`)}
  <rect y="176" width="480" height="76" fill="${C.sea}"/><path d="M14 192H46M60 200H130M180 214H270M330 196H420" stroke="${C.seaLight}" stroke-width="5" stroke-linecap="round"/>
  <path d="M424 188H474Q468 206 456 206H440Q428 206 424 188Z" fill="#A9552B"/><path d="M448 188V112" stroke="#8F5629" stroke-width="5" stroke-linecap="round"/><path d="M452 116Q474 146 474 180H452Z" fill="#fff"/><path d="M444 126Q430 150 426 180H444Z" fill="${C.yellow}"/>
  <path d="M0 250Q30 240 60 244Q180 222 300 238T420 232L480 226V360H0Z" fill="${C.sand}"/>
  ${side(`<path d="M256 330L292 132" stroke="#fff" stroke-width="9" stroke-linecap="round"/><path d="M196 164Q232 74 306 98Q368 122 352 206Q316 176 276 186Q240 150 196 164Z" fill="${C.red}"/><path d="M240 156Q264 104 306 98Q316 140 302 178L276 186Q260 166 240 156Z" fill="#FFF7EA"/>
  <g fill="#E0AE62"><rect x="74" y="238" width="124" height="82" rx="6"/><rect x="58" y="206" width="42" height="114" rx="5"/><rect x="172" y="206" width="42" height="114" rx="5"/></g>
  <g fill="#F2C983"><rect x="74" y="238" width="84" height="82" rx="6"/><rect x="58" y="206" width="28" height="114" rx="5"/><rect x="172" y="206" width="28" height="114" rx="5"/></g>
  <path d="M50 208L79 166L108 208Z" fill="${C.orange}"/><path d="M164 208L193 166L222 208Z" fill="${C.orange}"/><path d="M116 320V288Q136 266 156 288V320Z" fill="#8F5629"/>
  <path d="M136 238V196" stroke="#8F5629" stroke-width="5"/><path d="M138 196L172 207L138 220Z" fill="${C.blue}"/>`)}
  <g fill="none" stroke="#D8452F" stroke-width="6" stroke-linecap="round"><path d="M18 318L6 328M24 326L16 338M64 318L76 328M58 326L66 338M20 300L10 286M62 300L72 286"/></g><g fill="#F0705C"><path d="M10 288C-4 280 0 262 12 262L11 274L22 268C24 280 20 288 10 288Z"/><path d="M72 288C86 280 82 262 70 262L71 274L60 268C58 280 62 288 72 288Z"/><ellipse cx="41" cy="310" rx="29" ry="21"/></g>
  <path d="M32 294V284M50 294V284" stroke="#F0705C" stroke-width="5"/><circle cx="32" cy="281" r="8" fill="#fff"/><circle cx="50" cy="281" r="8" fill="#fff"/><circle cx="33" cy="282" r="4.2" fill="${C.ink}"/><circle cx="49" cy="282" r="4.2" fill="${C.ink}"/><path d="M33 312q8 8 16 0" fill="none" stroke="${C.ink}" stroke-width="3.5" stroke-linecap="round"/><ellipse cx="24" cy="310" rx="5" ry="3.5" fill="#FFB3A4"/><ellipse cx="58" cy="310" rx="5" ry="3.5" fill="#FFB3A4"/>
  ${star(444, 318, 23, C.orange, 12)}<g fill="#FFD9A8"><circle cx="444" cy="318" r="3"/><circle cx="444" cy="306" r="2.4"/><circle cx="455" cy="315" r="2.4"/><circle cx="451" cy="328" r="2.4"/><circle cx="437" cy="327" r="2.4"/><circle cx="433" cy="314" r="2.4"/></g>`;

const sea = `<defs>${lin('s', '#6FD0DB', '#0F5C7A')}</defs><rect width="360" height="360" fill="url(#s)"/><g fill="#fff" opacity=".14"><path d="M60 0L120 0L70 300L-20 300Z"/><path d="M190 0L236 0L250 280L170 280Z"/></g>
  <path d="M0 312Q80 280 170 304T360 292V360H0Z" fill="#E9C27C"/><path d="M0 336Q120 306 240 330T360 322V360H0Z" fill="#CF9F55"/>
  <g fill="none" stroke-linecap="round" stroke-width="13"><path d="M62 322C48 284 78 262 62 222" stroke="#2F8F62"/><path d="M88 324C102 296 78 278 94 246" stroke="#46B07A"/><path d="M302 316C318 276 288 252 304 210" stroke="#2F8F62"/></g>
  <path d="M246 316Q236 268 252 246M252 292Q274 280 272 256M246 300Q226 288 226 266" fill="none" stroke="#F0705C" stroke-width="13" stroke-linecap="round"/>`;
const hills = `<defs>${lin('s', '#7CC7EE', '#F3F7DE')}</defs><rect width="360" height="360" fill="url(#s)"/><circle cx="286" cy="82" r="30" fill="#FFE79A"/>${cloud(60, 96, 1, '#fff')}${cloud(188, 62, 0.7, '#fff')}
  <path d="M-20 260Q60 130 160 236T380 190V360H-20Z" fill="#A9D27C"/><path d="M-20 290Q110 196 220 268T380 250V360H-20Z" fill="#7DB85A"/>
  <g><rect x="292" y="196" width="10" height="36" fill="${C.woodDark}"/><circle cx="297" cy="180" r="25" fill="#4F9A46"/><circle cx="74" cy="196" r="20" fill="#6FAE4E"/><rect x="70" y="208" width="8" height="30" fill="${C.woodDark}"/></g>
  <rect y="290" width="360" height="70" fill="#5E9A45"/><rect y="296" width="360" height="18" fill="#B98A58"/><path d="M0 298H360" stroke="#6E7683" stroke-width="5"/>${Array.from({ length: 13 }, (_, i) => `<rect x="${i * 30}" y="301" width="14" height="10" fill="${C.woodDark}"/>`).join('')}`;

const fish = `<path d="M112 46L148 18Q142 46 148 74Z" fill="#E2622A"/><ellipse cx="66" cy="46" rx="60" ry="40" fill="#FF9A3D"/><path d="M66 86A60 40 0 0 0 126 42C112 66 80 76 28 72Q44 86 66 86Z" fill="#E2622A" opacity=".7"/>
  <path d="M66 7Q84 46 66 85" fill="none" stroke="#FFF3DF" stroke-width="13"/><path d="M96 14Q112 46 96 78" fill="none" stroke="#FFF3DF" stroke-width="9"/><path d="M50 8Q70 -10 90 10Z" fill="#E2622A"/>
  <circle cx="36" cy="38" r="12" fill="#fff"/><circle cx="33" cy="38" r="6.5" fill="${C.ink}"/><path d="M12 58q9 7 17 0" fill="none" stroke="${C.ink}" stroke-width="4" stroke-linecap="round"/>`;
const train = `<rect x="6" y="54" width="82" height="50" rx="8" fill="${C.yellow}"/><rect x="16" y="62" width="26" height="22" rx="4" fill="#FFF7EA"/><rect x="52" y="62" width="26" height="22" rx="4" fill="#FFF7EA"/><rect x="86" y="92" width="22" height="7" fill="#444B58"/>
  <rect x="104" y="28" width="50" height="76" rx="7" fill="${C.red}"/><rect x="98" y="20" width="62" height="12" rx="6" fill="${C.redDark}"/><rect x="113" y="42" width="32" height="26" rx="4" fill="#CDEBF5"/><rect x="150" y="56" width="66" height="48" rx="14" fill="${C.red}"/><rect x="184" y="24" width="18" height="36" rx="4" fill="#444B58"/><rect x="178" y="18" width="30" height="11" rx="5" fill="#2B2F3A"/><circle cx="212" cy="78" r="9" fill="#FFE79A"/>
  <g fill="#2B2F3A"><circle cx="28" cy="108" r="13"/><circle cx="66" cy="108" r="13"/><circle cx="124" cy="106" r="16"/><circle cx="162" cy="109" r="12"/><circle cx="194" cy="109" r="12"/></g><g fill="#C7CDD8"><circle cx="28" cy="108" r="5"/><circle cx="66" cy="108" r="5"/><circle cx="124" cy="106" r="6"/><circle cx="162" cy="109" r="4.5"/><circle cx="194" cy="109" r="4.5"/></g>`;

export const BUILTIN_ART = [
  ['story_0', 360, 360, 0, rabbit], ['story_1', 360, 360, 0, pig], ['story_2', 360, 360, 0, frog],
  ['photo_0', 480, 360, 0, cat], ['photo_1', 360, 480, 0, cake], ['photo_2', 480, 360, 0, sandcastle],
  ['show_0', 360, 360, 0, sea], ['show_1', 360, 360, 0, hills],
  ['show_fish', 152, 92, 1, fish], ['show_train', 224, 124, 1, train],
];
