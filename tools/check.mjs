// 自动检查：node tools/check.mjs
// 像孩子一样操作整套界面，截图存到 build/shots/，并检查跳转、内存和重绘量。
import { mkdirSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { boot, sheet } from '../sim/runtime.mjs';

const dir = fileURLToPath(new URL('../build/shots/', import.meta.url));
mkdirSync(dir, { recursive: true });
let bad = 0;
const ok = (name, pass, info = '') => { if (!pass) bad++; console.log(`${pass ? '通过' : '失败'}  ${name}${info ? '  ' + info : ''}`); };
const kb = (n) => (n / 1024).toFixed(1) + ' KB';
const HOME = [180, 336];

// ---------- 1. 桌面和小伙伴 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(700); snap();
  ok('开机进入桌面', ui.app() === 'home');
  for (let i = 0; i < 5; i++) { ui.swipe(-190); snap(); }
  ui.swipe(-190);
  ok('左滑六次转一圈，每页都念名字', ui.said().join('|') === '听故事|拔萝卜|玩游戏|看照片|看动画|我是小草莓，点点我，跟我说话吧', ui.said().join('、'));
  ui.ex.ui_touch(250, 180, 1); ui.run(33); ui.ex.ui_touch(200, 180, 1); ui.run(33); ui.ex.ui_touch(90, 180, 1); ui.run(66); snap();
  ui.ex.ui_touch(250, 180, 1); ui.run(66); ui.ex.ui_touch(250, 180, 0); ui.run(400);
  ok('滑到一半拖回来，仍停在原页', ui.app() === 'home' && ui.said().length === 6);
  ui.tap(180, 200); ui.run(200); snap();
  ok('点小伙伴开始对话', ui.log.some(l => l[0] === 'talk'));
  ui.run(900); ui.swipe(-190); const said = ui.said().length; ui.ex.ui_voice(1); ui.run(600);
  ok('对话时滑回小伙伴，但不插嘴', ui.said().length === said);
  ui.ex.ui_voice(1); ui.ex.ui_level(70); ui.run(500); snap();
  ui.ex.ui_voice(2); ui.run(700); snap();
  ui.ex.ui_voice(3); ui.ex.ui_level(85); ui.run(400); snap();
  sheet(dir + '1-home.png', shots);
}

// ---------- 2. 听故事、玩游戏 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(100); ui.swipe(-190); ui.tap(180, 180); ui.run(130); snap(); ui.run(900); snap();
  ok('点月亮打开故事', ui.app() === 'story');
  ui.swipe(-190); snap(); ui.tap(180, 150); ui.run(1000); ui.run(5000); snap();
  ui.run(8000); snap(); ui.tap(180, 150); ui.run(300); snap(); ui.tap(180, 150); ui.run(11600); snap();
  ok('故事讲完会说一声', ui.said().at(-1) === '月亮圆啦，故事讲完啦');
  ui.run(4500);
  ui.tap(...HOME); ui.run(900);
  ok('点探头的小伙伴回桌面', ui.app() === 'home');
  sheet(dir + '2-story.png', shots.splice(0));

  // 拔萝卜：三下拔出一根，五根一轮
  ui.swipe(-190); snap(); ui.tap(180, 180); ui.run(1800); snap();
  ok('点篮子打开菜地', ui.app() === 'garden');
  // 每个坑里有多少绿叶子。拔过以后要在原来的坑里长回来
  const leaves = () => { const f = ui.rgb(); return [76, 180, 284].map(c => { let n = 0; for (let y = 160; y < 214; y++) for (let x = c - 40; x < c + 40; x++) { const [r, g, b] = f.subarray((y * 360 + x) * 3); if (g > r + 30 && g > b + 40 && g < 175) n++; } return n; }); };
  const full3 = leaves(); let regrown = true;
  ui.tap(180, 90); ui.run(500);
  ok('点小兔子会告诉你怎么玩', ui.said().at(-1) === '我想吃胡萝卜，点点绿叶子！');
  const heard = (s) => ui.said().filter(x => x === s).length, LAST = '五根胡萝卜，小兔子吃饱啦！', n1 = ui.said().length;
  for (let i = 0; i < 80 && !heard(LAST); i++) {
    const n = ui.said().length;
    ui.tap([76, 180, 284][i % 9 / 3 | 0], 215); ui.run(i < 3 ? 160 : 520);
    if (i < 3 || (ui.said().length > n && /地鼠|三根|吃饱/.test(ui.said().at(-1)))) snap();
    if (i === 2) { ui.run(420); snap(); }
  }
  ok('拔出五根，一根一根数', ui.said().slice(n1).filter(s => s.includes('根')).join('|') === '一根！|两根！|三根！|四根！|' + LAST);
  ok('每一轮遇到一次小地鼠', heard('哎呀，是小地鼠！') === 1);
  ui.run(900); snap(); const n2 = ui.said().length; ui.tap(76, 215); ui.run(200);
  ok('小兔子跳舞时先不拔', ui.said().length === n2);
  ui.run(2600); snap();
  for (let i = 0; i < 6 && heard('一根！') < 2; i++) { ui.tap(284, 215); ui.run(600); }
  ok('吃饱后能再来一轮，不会误退出', heard('一根！') === 2 && ui.app() === 'garden');
  for (const x of [76, 180, 284, 76]) {
    for (let k = 0; k < 3; k++) { ui.tap(x, 215); ui.run(330); }
    ui.run(ui.said().at(-1).includes('地鼠') ? 3600 : 1700);
    regrown &&= leaves().every((n, i) => Math.abs(n - full3[i]) < full3[i] / 5);
  }
  ok('拔过的坑会在原地长出新叶子', regrown, leaves().join('/'));
  sheet(dir + '2-garden.png', shots.splice(0));

  ui.tap(...HOME); ui.run(900); ui.swipe(-190); ui.tap(180, 180); ui.run(1200); snap();
  ok('点皮球打开游戏', ui.app() === 'game');
  let pops = 0;
  const FULL = '哇，十根胡萝卜，小兔子吃饱啦！', popped = () => ui.log.filter(l => l[0] === 'sfx' && l[1] === 2).length;
  const poke = (i) => { ui.tap(80 + (i * 67) % 200, 90 + (i * 41) % 190); ui.run(120); };
  for (let i = 0; i < 400 && ui.said().at(-1) !== FULL; i++) {
    const before = popped();
    poke(i);
    if (popped() > before && [1, 6, 9].includes(++pops)) snap();
  }
  ok('戳泡泡时不会误退出', ui.app() === 'game');
  ok('乱戳也能集满十根胡萝卜', ui.said().at(-1) === FULL);
  ui.run(1100); snap(); const full = popped();
  for (let i = 0; i < 8; i++) poke(i);
  snap(); ui.run(3600); snap();
  const still = popped() === full;
  for (let i = 0; i < 60 && popped() === full; i++) poke(i);
  ok('小兔子吃完，马上能再玩一轮', still && popped() > full && ui.app() === 'game');
  sheet(dir + '2-game.png', shots);
}

// ---------- 3. 相册、小剧场、别的应用里喊小伙伴 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(100); ui.ex.ui_open(3); ui.run(900); snap(); ui.tap(120, 200); ui.run(420); snap(); ui.swipe(-190); snap();
  ui.ex.ui_open(4); ui.run(700); snap(); ui.run(1000); snap(); ui.run(1300); snap();
  ui.tap(180, 150); ui.run(200); snap();
  ui.swipe(-190); ui.run(1200); ui.run(1900); snap();
  ok('小剧场左右滑换节目', ui.said().includes('小火车出发啦'));
  ui.ex.ui_voice(1); ui.ex.ui_level(60); ui.run(700); snap();
  ui.ex.ui_voice(3); ui.ex.ui_level(80); ui.run(500); snap();
  ui.ex.ui_open(1); ui.run(1000); ui.ex.ui_voice(0); ui.run(400);
  ui.tap(180, 150); ui.run(2500); const tales = () => ui.said().filter(s => s.startsWith('从前')).length, n0 = tales();
  ui.ex.ui_voice(1); ui.run(600); const quiet = ui.said().at(-1) === ''; ui.ex.ui_voice(0); ui.run(600);
  ok('讲故事时喊它会停下，聊完接着讲', quiet && tales() === n0 + 1);
  ok('在动画里说"听故事"能直接切换', ui.app() === 'story');
  sheet(dir + '3-media-voice.png', shots);
}

// ---------- 4. 家长设置、晚安、时间到 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(100); ui.tap(180, 60, 1700); ui.run(900); snap();
  ok('按住头顶进入家长设置', ui.app() === 'parent');
  let inside = false;
  for (const x of [92, 180, 268]) {
    ui.tap(x, 236); ui.run(900);
    if (ui.app() === 'parent') { inside = true; break; }
    ui.tap(180, 60, 1700); ui.run(900);
  }
  ok('算对了才能进', inside); snap();
  const n = ui.log.length;
  ui.ex.ui_touch(180, 18, 1); ui.run(66); ui.ex.ui_touch(300, 78, 1); ui.run(100); ui.ex.ui_touch(300, 78, 0); ui.run(100); snap();
  ok('转动旋钮会通知固件', ui.log.slice(n).some(l => l[0] === 'setting'), JSON.stringify(ui.log.slice(n).filter(l => l[0] === 'setting').at(-1)));
  ui.tap(232, 262); ui.run(100); snap(); ui.tap(232, 262); ui.run(100); snap();
  ui.tap(232, 262); ui.run(100); snap(); ui.tap(180, 166); ui.run(900); snap();
  ok('家长可以换小伙伴，并通知固件保存', ui.log.at(-1).join() === 'setting,3,1' || ui.log.some(l => l.join() === 'setting,3,1'));
  ui.tap(...HOME); ui.run(900);
  ui.ex.ui_bedtime(1); ui.run(1500); snap(); ui.swipe(-190); snap(); ui.swipe(-190); ui.run(100);
  ok('晚安时间只剩小伙伴和故事', ui.ex.ui_open(2) === 0 && ui.ex.ui_open(4) === 0 && ui.said().slice(-2).join('|') === '听故事|我是小柿子，点点我，跟我说话吧');
  ui.ex.ui_bedtime(0); ui.run(900); ui.ex.ui_time_up(1); ui.run(1500);
  ok('时间到了打不开别的应用', ui.ex.ui_open(1) === 0 && ui.app() === 'home');
  sheet(dir + '4-parent-night.png', shots);
}

// ---------- 5. 换角色、断网、没有内容 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  for (const theme of [0, 1, 2]) {
    ui.ex.ui_theme(theme); ui.run(1000); snap();
    ui.ex.ui_voice(1); ui.ex.ui_level(80); ui.run(500); snap(); ui.ex.ui_voice(4); ui.run(400); snap(); ui.ex.ui_voice(0); ui.run(200);
    ui.ex.ui_open(3); ui.run(900); ui.ex.ui_voice(3); ui.ex.ui_level(80); ui.run(700); snap(); ui.ex.ui_voice(0); ui.run(400); ui.ex.ui_open(0); ui.run(900);
    ui.ex.ui_bedtime(1); ui.run(1500); snap(); ui.ex.ui_bedtime(0); ui.run(900);
  }
  ui.swipe(-190);
  ui.swipe(190);
  ok('每个角色都会自我介绍', [1, 0, 2, 0].every(k => { const a = ui.said().at(-1); ui.ex.ui_theme(k); ui.run(900); ui.swipe(-190); ui.swipe(190); return a !== ui.said().at(-1) && ui.said().at(-1).startsWith('我是' + ['小草莓', '小柿子', '小兔子'][k]); }));
  const talks = () => ui.log.filter(l => l[0] === 'talk').length, t0 = talks();
  ui.ex.ui_offline(1); ui.tap(180, 200); ui.run(300);
  ok('断网时点它，会提议离线玩法', talks() === t0 && ui.said().at(-1).includes('连不上网'));
  ui.ex.ui_offline(0); ui.ex.ui_empty(1);
  for (const [i, name] of [[1, '故事'], [3, '照片'], [4, '动画']]) {
    ui.ex.ui_open(i); ui.run(1200); ui.tap(180, 150); ui.swipe(-190); ui.run(1500);
    ok(`没有${name}时说清楚，不死机`, ui.said().some(s => s.startsWith(`还没有${name}`)));
    ui.tap(...HOME); ui.run(900);
  }
  ok('没有内容也能回桌面', ui.app() === 'home');
  ui.ex.ui_code(1); ui.run(200); snap(); ui.tap(180, 180); ui.run(300);
  ok('激活提示会挡住下面的操作', ui.app() === 'home' && ui.log.filter(l => l[0] === 'talk').length === t0);
  ui.ex.ui_code(0); ui.run(200);
  // 没联网时，给大人看的提示不能挡着孩子玩
  const pops = () => ui.log.filter(l => l[0] === 'sfx' && l[1] === 2).length;
  ui.ex.ui_open(2); ui.run(1200); ui.ex.ui_code(1); ui.run(300); snap();
  const p0 = pops();
  for (let i = 0; i < 60 && pops() === p0; i++) { ui.tap(80 + (i * 67) % 200, 90 + (i * 41) % 190); ui.run(120); }
  ok('正在玩时不弹出大人的提示', ui.app() === 'game' && pops() > p0);
  ui.tap(...HOME); ui.run(900); snap(); ui.tap(180, 200); ui.run(300);
  ok('回到桌面才显示提示', ui.app() === 'home' && talks() === t0);
  ui.tap(...HOME); ui.run(300); snap(); ui.tap(180, 200); ui.run(300);
  ok('点小伙伴能收起提示，接着玩', ui.app() === 'home' && talks() === t0 + 1);
  ui.ex.ui_open(2); ui.run(1200); ui.ex.ui_code(1); ui.run(100); ui.ex.ui_code(0); ui.tap(...HOME); ui.run(900); ui.tap(180, 200); ui.run(300);
  ok('联网成功后，等着的提示不再出现', ui.app() === 'home' && talks() === t0 + 2);
  sheet(dir + '5-themes.png', shots);
}

// ---------- 6. 内存和重绘量 ----------
{
  const ui = await boot(), QSPI = 40e6;      // 80 MHz × 4 线，理论每秒 40 MB
  ui.run(1000);
  const lap = () => { for (const a of [1, 2, 3, 4, 5, 0]) { ui.ex.ui_open(a); ui.run(1600); if (a !== 2 && a) ui.swipe(-190); ui.run(1800); } };
  lap(); lap();
  const m0 = ui.ex.ui_mem_used();
  for (let i = 0; i < 10; i++) lap();
  const grow = ui.ex.ui_mem_used() - m0;
  ok('来回切换 60 次应用，内存不增长', Math.abs(grow) < 1024, `变化 ${grow} 字节；当前 ${kb(ui.ex.ui_mem_used())}，峰值 ${kb(ui.ex.ui_mem_peak())}`);
  const cost = (name, setup, ms, limit, level) => {
    setup(); const px = []; for (let t = 0; t < ms; t += 99) { if (level) ui.ex.ui_level(20 + (t * 37) % 80); px.push(...ui.run(99)); } const avg = px.reduce((a, b) => a + b, 0) / px.length;
    ok(`${name}重绘量`, avg / 129600 < limit, `平均每帧 ${(avg / 1296).toFixed(0)}% 屏，光传输约 ${(avg * 2 / QSPI * 1000).toFixed(1)} 毫秒（上限 ${limit * 100}%）`);
  };
  cost('小伙伴待机', () => ui.run(600), 4000, 0.15);
  cost('小伙伴听', () => { ui.ex.ui_voice(1); ui.ex.ui_level(70); ui.run(300); }, 2000, 0.35, true);
  cost('小伙伴说话', () => { ui.ex.ui_voice(3); ui.ex.ui_level(70); ui.run(300); }, 2000, 0.25, true);
  cost('戳泡泡', () => { ui.ex.ui_voice(0); ui.ex.ui_open(2); ui.run(1200); }, 3000, 0.8);
  cost('拔萝卜', () => { ui.ex.ui_open(5); ui.run(1800); }, 3000, 0.3);
  cost('听故事', () => { ui.ex.ui_open(1); ui.run(1200); ui.tap(180, 150); ui.run(900); }, 3000, 0.3);
}
console.log(bad ? `\n${bad} 项没通过` : '\n全部通过。截图在 build/shots/，改完界面一定要打开看。');
process.exit(bad ? 1 : 0);
