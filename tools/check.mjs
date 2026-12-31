// 自动检查：node tools/check.mjs
// 像孩子一样操作整套界面，截图存到 build/shots/，并检查跳转、内存和重绘量。
import { existsSync, mkdirSync, readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { createRequire } from 'node:module';
import { boot as start, sheet } from '../sim/runtime.mjs';

const dir = fileURLToPath(new URL('../build/shots/', import.meta.url)), jsQR = createRequire(new URL('../.deps/node/package.json', import.meta.url))('jsqr');
mkdirSync(dir, { recursive: true });
let bad = 0;
const ok = (name, pass, info = '') => { if (!pass) bad++; console.log(`${pass ? '通过' : '失败'}  ${name}${info ? '  ' + info : ''}`); };
const kb = (n) => (n / 1024).toFixed(1) + ' KB';
const all = [], boot = async (seed) => { const ui = await start(seed); all.push(ui); return ui; };
const HOME = [180, 336];
const count = (ui, name) => ui.log.filter(l => l[0] === name).length;
const buddy = (ui) => { const [r, g, b] = ui.rgb().subarray((350 * 360 + 180) * 3); return r > 215 && g < 120 && b < 130; };      // 小草莓在不在屏幕下面

// ---------- 1. 桌面和小伙伴 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(700); snap();
  ok('开机进入桌面', ui.app() === 'home');
  for (let i = 0; i < 6; i++) { ui.swipe(-190); snap(); }
  ui.swipe(-190);
  ok('左滑七次转一圈，每页都念名字', ui.said().join('|') === '听故事|点星星|拔萝卜|玩游戏|看照片|看动画|我是小草莓，点点我，跟我说话吧', ui.said().join('、'));
  ui.ex.ui_touch(250, 180, 1); ui.run(33); ui.ex.ui_touch(200, 180, 1); ui.run(33); ui.ex.ui_touch(90, 180, 1); ui.run(66); snap();
  ui.ex.ui_touch(250, 180, 1); ui.run(66); ui.ex.ui_touch(250, 180, 0); ui.run(400);
  ok('滑到一半拖回来，仍停在原页', ui.app() === 'home' && ui.said().length === 7);
  ui.tap(180, 200); ui.run(200); snap();
  ok('点小伙伴开始对话', ui.log.some(l => l[0] === 'talk'));
  ui.run(900); ui.swipe(-190); const said = ui.said().length; ui.ex.ui_voice(1); ui.run(600);
  ok('对话时滑回小伙伴，但不插嘴', ui.said().length === said);
  ui.ex.ui_voice(1); ui.ex.ui_level(70); ui.run(500); snap();
  ui.ex.ui_voice(2); ui.run(700); snap();
  ui.ex.ui_voice(3); ui.ex.ui_level(85); ui.run(400); snap();
  ui.swipe(-190);
  ok('聊到一半滑走就挂断，接着念这一页的名字', count(ui, 'hang_up') === 1 && ui.said().at(-1) === '听故事');
  ui.swipe(190); ui.ex.ui_voice(1); ui.run(300); ui.tap(180, 60, 1700); ui.run(900);
  ok('聊到一半进家长设置，也会挂断', count(ui, 'hang_up') === 2 && ui.app() === 'parent');
  sheet(dir + '1-home.png', shots);
}

// ---------- 1b. 聊天时的小白板 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb()), words = () => ui.texts().replace(/\n/g, '');
  // 一页一页看完，拼起来
  let pages = [], cut = 0, area;
  const read = (ms) => { for (let t = 0; t < ms; t += 99) { ui.run(99); if (words() !== (pages.at(-1) ?? '')) { pages.push(words()); inside(); } } };
  // 屏幕是圆的：白板伸到圆外面的地方不能有字，有就是被切掉了。area：没有爪子和圆角的那几行
  const inside = () => { const f = new Uint16Array(ui.ex.memory.buffer, ui.ex.ui_fb(), 129600); for (let y = area[0]; y < area[1]; y++) for (let x = 26; x < 334; x++) if (Math.hypot(x - 179.5, y - 179.5) > 178 && (f[y * 360 + x] >> 11) < 26) cut++; };
  const LONG = '好呀，从前有一只小兔子，它住在一座圆圆的小山上，每天晚上都要看着月亮睡觉。有一天月亮不见了，小兔子就提着灯笼去找它，你猜它找到了没有？';
  ui.run(100);
  for (const k of [0, 1, 2]) {
    ui.ex.ui_theme(k); ui.run(1000); area = [k ? 310 : 292, 356];
    ui.ex.ui_voice(4); ui.run(400); const blank = words();
    ui.ex.ui_voice(1); ui.ex.ui_level(60); ui.run(400); snap(); const hint = words();
    pages = []; ui.ex.ui_voice(2); ui.heard('给我讲一个小兔子的故事吧。'); read(300); snap(); read(2500);
    ok(`${['小草莓', '小蓝猫', '小兔子'][k]}：听的时候有提示，听到的话写出来`, blank === '' && hint === '我在听，你说吧' && pages.join('') === '你说：给我讲一个小兔子的故事吧。', pages.join('｜'));
    pages = []; ui.ex.ui_voice(3); ui.ex.ui_level(70); ui.says(LONG); read(300); snap(); read(2500); snap(); read(16000);
    ok('长长的回答一页一页写全，一字不差', pages.join('') === LONG, pages.join('｜'));
    ui.ex.ui_voice(1); ui.run(1800); const again = words(); ui.ex.ui_voice(0); ui.run(400);
    ok('说完又提示可以说话了，聊完就收走', again === hint && words() === '');
  }
  ok('字都在圆里面，没有被边上切掉', cut === 0, `切掉 ${cut} 个点`);
  ui.ex.ui_voice(3); ui.says('好呀😀，我们去玩吧🎉\n走！'); ui.run(300);
  ok('表情符号不写，也不留空框', words() === '好呀，我们去玩吧 走！', words());
  ui.says('% self.toy.open_app'); ui.run(300);
  ok('小智自己用的工具名不写出来', words() === '好呀，我们去玩吧 走！');
  ui.ex.ui_theme(0); ui.run(1000);
  ok('聊到一半换小伙伴，字还在', words() === '好呀，我们去玩吧 走！');
  ui.ex.ui_voice(0); ui.run(500); ui.ex.ui_open(3); ui.run(900); ui.ex.ui_voice(1); ui.run(500); snap(); const top = words();
  ui.ex.ui_voice(3); ui.ex.ui_level(70); ui.says(LONG); area = [2, 62]; pages = []; read(700); snap(); read(8000);
  ok('看照片时喊它，字写在上面，也没有被切掉', top === '我在听，你说吧' && LONG.startsWith(pages.slice(0, -1).join('')) && pages.length > 2 && cut === 0, pages.join('｜'));
  ui.ex.ui_voice(0); ui.run(500); ui.ex.ui_open(0); ui.run(900);
  ui.ex.ui_offline(1); ui.tap(180, 200); ui.run(400); snap();
  ok('连不上网时，说的话也写出来', words().includes('连不上网'), words());
  ui.run(9000);
  ok('过一会儿自己收走', words() === '');
  sheet(dir + '1-talk.png', shots);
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
  ui.swipe(-190); ui.swipe(-190); snap(); ui.tap(180, 180); ui.run(1800); snap();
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

// ---------- 2b. 点星星：七颗连成一幅画，六幅画唱完《小星星》 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  const SKY = [...readFileSync(new URL('../ui/app_stars.c', import.meta.url), 'utf8').matchAll(/\{ART_SKY_\w+, "([^"]+)", "(\d+)", \{(.+?)\}\},/g)]
    .map(([, say, tune, at]) => ({ say, tune, at: [...at.matchAll(/(\d+), (\d+)/g)].map(([, x, y]) => [+x, +y]) }));
  const sung = () => ui.log.filter(l => l[0] === 'sfx' && l[1] >= 7).map(l => l[1] - 7).join(''), since = (n) => ui.said().slice(n);
  const poke = ([x, y], ms = 260) => { ui.tap(x, y); ui.run(ms); }, ORDER = [3, 0, 5, 2, 6, 1, 4];
  const wake = (n, order = ORDER) => order.forEach(k => poke([SKY[n].at[k][0] + 12, SKY[n].at[k][1] - 10]));
  // 点完一幅，看它连成线、变成画，等下一幅。返回这一幅里唱了哪些音、念了什么
  const round = (n, play = () => wake(n)) => { const a = sung().length, b = ui.said().length; play(); ui.run(2700); snap(); ui.run(1500); snap(); ui.tap(180, 150); ui.run(n === 5 ? 7000 : 4000); return [sung().slice(a), since(b).join('|')]; };
  const right = ([notes, words], n, extra = '') => notes === extra + SKY[n].tune && words === SKY[n].say;
  ok('六幅画各有七颗，都在屏幕里，隔得开，离小伙伴也够远', SKY.length === 6 && SKY.every(({ at }) => at.length === 7 && at.every(([x, y], i) => Math.hypot(x - 180, y - 180) < 144 && y < 236 && at.every(([u, v], k) => k === i || Math.hypot(x - u, y - v) > 78))));

  ui.run(100); ui.swipe(-190); ui.swipe(-190); snap(); ui.tap(180, 180); ui.run(1800); snap();
  ok('点水晶球打开点星星', ui.app() === 'stars');
  const n0 = ui.said().length; ui.run(20000);
  ok('没人点时提醒一声，只说一次', since(n0).length === 1 && /^还有小(星星|爱心)在睡觉，点点它！$/.test(since(n0)[0]), since(n0).join('、'));
  let pokes = 0; const n1 = ui.said().length;
  round(0, () => { for (; pokes < 200 && ui.said().length === n1; pokes++) { poke([60 + (pokes * 67) % 240, 40 + (pokes * 41) % 220], 120); if ([2, 6].includes(pokes)) snap(); } });
  ok('乱点也能全叫醒，不会误退出', ui.said()[n1] === SKY[0].say && ui.app() === 'stars', `点了不到 ${pokes} 下`);
  let own;
  const second = round(1, () => { wake(1, ORDER.slice(0, 3)); const a = sung().length; poke(SKY[1].at[ORDER[1]]); own = sung().slice(a); wake(1, ORDER.slice(3)); });
  ok('打乱顺序点，唱出来还是《小星星》；醒了的再点，唱它自己的音', right(second, 1, SKY[1].tune.slice(0, 3) + SKY[1].tune[1] + SKY[1].tune.slice(3)) && own === SKY[1].tune[1], second.join(' '));
  const third = round(2, () => { const at = SKY[2].at; at.forEach(([x, y], i) => { const [u, v] = at[Math.max(0, i - 1)]; for (let k = 1; k <= 5; k++) { ui.ex.ui_touch(u + (x - u) * k / 5 | 0, v + (y - v) * k / 5 | 0, 1); ui.run(33); } if (i === 4) snap(); }); ui.ex.ui_touch(...at[6], 0); ui.run(300); });
  ok('手指划过去，能叫醒一串', right(third, 2, SKY[2].tune), third.join(' '));
  let quiet, hung;
  const fourth = round(3, () => { wake(3, ORDER.slice(0, 5)); const a = ui.log.length; ui.ex.ui_voice(1); ui.ex.ui_level(60); ui.run(9000); snap(); quiet = !ui.log.slice(a).some(l => l[0] === 'say' || l[0] === 'sfx'); ui.tap(...SKY[3].at[ORDER[5]]); ui.run(600); hung = count(ui, 'hang_up') === 1 && sung().length === ui.log.filter(l => l[0] === 'sfx' && l[1] >= 7).length && !ui.log.slice(a).some(l => l[0] === 'sfx' && l[1] >= 7); wake(3, ORDER.slice(5)); });
  ok('喊小伙伴时停下来等，不插嘴；聊完接着点', quiet && hung && right(fourth, 3, SKY[3].tune), fourth.join(' '));
  const cheers = ui.log.filter(l => l[0] === 'sfx' && l[1] === 3).length;
  ok('点画出来的东西，它会跳一下', cheers === 4, `${cheers} 次`);
  const last = [round(4), round(5), round(0)];
  ok('六幅画唱完一首歌，再从头来', last.every((r, i) => right(r, (i + 4) % 6, SKY[(i + 4) % 6].tune)) && SKY.map(p => p.tune).join('') === '004455433221104433221443322100445543322110', last.map(r => r[1]).join('、'));
  wake(1); ui.run(4500); ui.tap(...HOME); ui.run(900); const out = ui.app() === 'home'; ui.tap(180, 180); ui.run(1800);
  ok('看着画就走了，下次进来是下一幅', out && ui.app() === 'stars' && right(round(2), 2, SKY[2].tune));
  sheet(dir + '2b-stars.png', shots, 6);
}

// ---------- 3. 相册、小剧场、别的应用里喊小伙伴 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(100); ui.ex.ui_open(3); ui.run(900); snap(); const first = buddy(ui); ui.run(4300); snap();
  ok('看照片时，小伙伴待几秒就躲起来，照片铺满屏幕', first && !buddy(ui));
  ui.swipe(-190); snap(); const away = !buddy(ui); ui.tap(...HOME); ui.run(420); snap();
  ok('翻照片时不出来，点一下才回来', away && buddy(ui) && ui.app() === 'album');
  // 喊它：来的是个小的，不能挡住照片。点一下就不聊了，这一下不算点照片
  ui.run(5000); const plain = ui.rgb(), hearts = () => ui.log.filter(l => l[0] === 'sfx' && l[1] === 3).length, h0 = hearts();
  ui.ex.ui_voice(3); ui.ex.ui_level(80); ui.says('这是你画的画吗？我也想学画画，你教教我好不好'); ui.run(700); snap();
  const now = ui.rgb(); let covered = 0;
  for (let i = 0; i < plain.length; i += 3) covered += plain[i] !== now[i] || plain[i + 1] !== now[i + 1] || plain[i + 2] !== now[i + 2];
  ok('喊它时只来个小的，加上说的话，照片还看得见', covered / 129600 > 0.05 && covered / 129600 < 0.3, `挡住 ${(covered / 1296).toFixed(0)}% 屏`);
  ui.tap(180, 120); ui.run(500);
  ok('点一下屏幕就不聊了，照片恢复原样', count(ui, 'hang_up') === 1 && hearts() === h0 && ui.rgb().equals(plain));
  ui.tap(180, 180); ui.run(300); ui.tap(...HOME); ui.run(900);
  ok('点一下照片，再点小伙伴，就回到桌面', ui.app() === 'home');

  const same = () => { const f = ui.rgb(); ui.run(300); return f.equals(ui.rgb()); };
  ui.ex.ui_open(4); ui.run(700); snap(); ui.run(1000); snap(); ui.run(3300); snap();
  ok('放动画时小伙伴也会躲起来', !buddy(ui) && !same());
  ui.tap(180, 150); ui.run(400); snap(); ui.run(5000);
  ok('点一下停住，它回来，一直等着', buddy(ui) && same());
  ui.swipe(-190); ui.run(1200); ui.run(1900); snap();
  ok('小剧场左右滑换节目', ui.said().includes('小火车出发啦'));
  ui.run(2500);
  ok('停住时换一个，放起来以后它照样躲', !buddy(ui) && !same());
  ui.ex.ui_voice(1); ui.ex.ui_level(60); ui.run(700); snap();
  ui.ex.ui_voice(2); ui.run(500); snap();
  ui.tap(180, 150); ui.run(600);
  ok('动画停着等它聊；不聊了，动画接着放', count(ui, 'hang_up') === 2 && !same());
  ui.ex.ui_voice(3); ui.ex.ui_level(80); ui.run(500); snap();
  ui.ex.ui_open(1); ui.run(1000); ui.ex.ui_voice(0); ui.run(400);
  ok('在动画里说"听故事"能直接切换', ui.app() === 'story');
  ui.tap(180, 150); ui.run(2500); const tales = () => ui.said().filter(s => s.startsWith('从前')).length, n0 = tales();
  ui.ex.ui_voice(1); ui.run(600); const quiet = ui.said().at(-1) === ''; ui.ex.ui_voice(0); ui.run(600);
  ok('讲故事时喊它会停下，聊完接着讲', quiet && tales() === n0 + 1);
  ui.ex.ui_voice(1); ui.run(600); snap(); ui.tap(180, 150); ui.run(600);
  ok('点一下不聊了，也接着讲', tales() === n0 + 2 && buddy(ui));
  ui.ex.ui_voice(1); ui.run(100); ui.ex.ui_voice(0); ui.run(60); ui.ex.ui_voice(1); ui.run(900); snap();
  const h1 = count(ui, 'hang_up'); ui.tap(180, 100); ui.run(600);
  ok('刚要走又被喊回来，还能接着聊', count(ui, 'hang_up') === h1 + 1);
  // 点开故事的同时喊它：故事要等聊完再讲
  ui.tap(...HOME); ui.run(900); ui.ex.ui_open(1); ui.run(1000); const n1 = tales();
  ui.tap(180, 150); ui.ex.ui_voice(1); ui.run(900); const waits = ui.said().at(-1) === ''; ui.ex.ui_voice(0); ui.run(500);
  ok('点开故事的同时喊它，聊完才开始讲', waits && ui.said().at(-1).startsWith('从前'), String(tales() - n1));
  sheet(dir + '3-media-voice.png', shots);
}

// ---------- 3b. 照片：平时铺满圆屏，一个点对一个点；按住 3 秒看完整的一张 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb()), hearts = () => ui.log.filter(l => l[0] === 'sfx' && l[1] === 3).length;
  const SIZES = [[360, 480], [480, 360], [360, 360], [360, 800], [1080, 360], [1080, 240], [360, 360]], CORNER = [0xF800, 0x07E0, 0x001F, 0xFFE0];      // 四个角涂红、绿、蓝、黄。最后一张是以前的网页裁好的圆
  const photos = SIZES.map(([w, h], i) => {
    const p = ui.ex.ui_alloc(w * h * 2), px = new Uint16Array(ui.ex.memory.buffer, p, w * h);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const edge = (x < 40 || x >= w - 40) && (y < 40 || y >= h - 40), cut = i === 6 && Math.hypot(x - 179.5, y - 179.5) > 180;
      px[y * w + x] = cut ? 0 : edge ? CORNER[(x >= 40) + 2 * (y >= 40)] : 0x4208 + (Math.imul(x * 7919 + y * 104729 + i, 2654435761) >>> 16 & 0x39E7);      // 每个点颜色都不同，错一个点也看得出来
    }
    ui.ex.ui_photo(i, p, w, h);
    return px.slice();
  });
  const N = SIZES.length, frame = () => new Uint16Array(ui.ex.memory.buffer, ui.ex.ui_fb(), 129600).slice(), equal = (a, b) => a.every((v, i) => v === b[i] || Math.hypot(i % 360 - 179.5, (i / 360 | 0) - 179.5) > 179);
  ui.ex.ui_own(N); ui.run(100); ui.ex.ui_open(3); ui.run(6000);
  const press = (ms) => { ui.ex.ui_touch(180, 150, 1); ui.run(ms); }, lift = () => { ui.ex.ui_touch(180, 150, 0); ui.run(66); };
  let sharp = true, whole = '', back = true, stays = true, silent = true;
  for (let i = 0; i < N; i++) {
    const [w, h] = SIZES[i], full = frame();
    if (Math.min(w, h) === 360) { const left = (w - 360) / 2, top = Math.round((h - 360) * .42); for (let y = 0; y < 360; y++) for (let x = 0; x < 360; x++) if (Math.hypot(x - 179.5, y - 179.5) < 179) sharp &&= full[y * 360 + x] === photos[i][(y + top) * w + x + left]; }
    snap(); press(3300); lift(); ui.run(6000); snap();
    const f = frame(); let x0 = 360, x1 = 0, y0 = 360, y1 = 0, out = 0;
    for (let k = 0; k < 129600; k++) if (f[k]) { const x = k % 360, y = k / 360 | 0; x0 = Math.min(x0, x); x1 = Math.max(x1, x + 1); y0 = Math.min(y0, y); y1 = Math.max(y1, y + 1); out += Math.hypot(x - 179.5, y - 179.5) > 179.5; }
    const k = (x1 - x0) / w, seen = [[20, 20], [w - 20, 20], [20, h - 20], [w - 20, h - 20]].every(([x, y], c) => { const v = f[Math.round(y0 + y * k - .5) * 360 + Math.round(x0 + x * k - .5)], want = CORNER[c]; return Math.abs((v >> 11) - (want >> 11)) < 6 && Math.abs((v >> 5 & 63) - (want >> 5 & 63)) < 12 && Math.abs((v & 31) - (want & 31)) < 6; });
    if (i === N - 1) { stays = equal(f, full); break; }
    if (out || !seen || Math.abs((y1 - y0) - h * k) > 1 + h / w || Math.abs(x0 + x1 - 360) > 1 || Math.abs(y0 + y1 - 360) > 1) whole += ` 第 ${i + 1} 张 ${x1 - x0}×${y1 - y0}`;
    const n = hearts(); ui.tap(180, 150); ui.run(6000); silent &&= hearts() === n; back &&= equal(frame(), full);
    ui.swipe(-190); ui.run(300);
  }
  ok('照片铺满时一个点对一个点，没有缩放过', sharp);
  ok('按住 3 秒是完整的一张：四个角都在圆里，长宽比不变，周围是黑的', !whole, whole);
  ok('点一下放回来，和原来一样，这一下不冒爱心', back && silent);
  ok('以前裁好的圆照片，按住也不变', stays);
  ui.swipe(-190); ui.run(6000);
  const full = frame(), n = hearts(); press(300); const early = hearts() - n; ui.run(200); const soon = hearts() - n; ui.run(2300); lift(); const late = hearts() - n; ui.run(6000);
  ok('手指还没抬起来就冒爱心；按 2.8 秒也不会变成整张', early === 0 && soon === 1 && late === 1 && equal(frame(), full), `${early} ${soon} ${late}`);
  press(3300); lift(); ui.run(600); const small = !equal(frame(), full); ui.swipe(-190); ui.swipe(190); ui.run(6000);
  ok('看着整张往后翻，再翻回来又是铺满的', small && equal(frame(), full));
  const said = () => ui.said().at(-1), before = said();
  press(3300); for (let x = 170; x >= 20; x -= 30) { ui.ex.ui_touch(x, 150, 1); ui.run(33); } ui.ex.ui_touch(20, 150, 0); ui.run(700);
  ok('按久了手不抬起来，接着划也能翻页', before === '自己放的照片 1' && said() === '自己放的照片 2', `${before} ${said()}`);
  ui.ex.ui_open(0); ui.run(1000); const held = ui.ex.ui_art_used(), mem = ui.ex.ui_mem_used();
  for (let i = 0; i < 8; i++) { ui.ex.ui_open(3); ui.run(900); if (i % 2) { press(3300); lift(); } if (i % 3) { press(3100); } ui.ex.ui_open(0); ui.run(1000); lift(); }
  ok('反复打开、缩小、中途离开，内存都还回去', ui.ex.ui_art_used() === held && Math.abs(ui.ex.ui_mem_used() - mem) < 1024, `图片 ${ui.ex.ui_art_used() - held}，界面 ${ui.ex.ui_mem_used() - mem} 字节`);
  sheet(dir + '3-photo.png', shots, 4);
}

// ---------- 4. 家长设置 ----------
// 圆圈上的按钮：角度从右边起顺时针
const around = (ui, r, deg) => { const a = deg * Math.PI / 180; ui.tap(Math.round(180 + r * Math.cos(a)), Math.round(180 + r * Math.sin(a))); ui.run(100); };
const digit = (ui, d) => around(ui, 143, 135 + (d + 9) % 10 * 30);
const door = (ui) => { ui.tap(180, 60, 1700); ui.run(900); };
const enter = (ui) => { door(ui); const [, a, b] = ui.texts().match(/(\d)×(\d)/), n = a * b; digit(ui, n / 10 | 0); digit(ui, n % 10); ui.run(900); };
const RING = { 声音: 150, 亮度: 190, 时间: 230, 伙伴: 270, 网络: 310, 内容: 350, 关于: 30 }, open = (ui, name) => { around(ui, 127, RING[name]); ui.run(100); };
const qr = (ui) => { const f = ui.rgb(), px = new Uint8ClampedArray(360 * 360 * 4); for (let i = 0; i < 129600; i++) { px.set(f.subarray(i * 3, i * 3 + 3), i * 4); px[i * 4 + 3] = 255; } return jsQR(px, 360, 360)?.data; };
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  const did = (name) => ui.log.filter(l => l[0] === name).map(l => l.slice(1).join()).join('|');
  ui.run(100); door(ui); snap();
  ok('按住头顶进入家长设置，先要答题', ui.app() === 'parent' && ui.texts().includes('请大人来回答'));
  for (const d of [1, 2, 3, 4, 5, 6]) digit(ui, d);
  ui.run(900);
  ok('孩子挨个乱按进不去，会被哄回桌面', ui.app() === 'home' && ui.said().at(-1) === '这里是大人用的，我们去玩吧');
  let passed = 0;
  for (let seed = 1; seed <= 12; seed++) { const u = await boot(seed); u.run(100); door(u); for (const d of [1, 2, 3, 4, 5, 6, 7, 8, 9, 0]) if (u.app() === 'parent') digit(u, d); u.run(900); passed += u.app() === 'parent'; }
  ok('换 12 道题，挨个乱按都进不去', passed === 0);
  enter(ui); ui.run(1000); snap();
  ok('答对了看到全部设置，中间是电量和时间', Object.keys(RING).every(n => ui.texts().includes(n)) && ui.texts().includes('82') && ui.texts().includes('9:41'), ui.texts().replace(/\n/g, ' '));

  open(ui, '声音'); snap();
  const turn = () => { ui.ex.ui_touch(180, 18, 1); ui.run(66); ui.ex.ui_touch(300, 78, 1); ui.run(100); ui.ex.ui_touch(300, 78, 0); ui.run(100); }, saved = () => did('setting').split('|').at(-1).split(',')[0];
  const names = ['最大音量', '屏幕亮度', '每天玩多久', '晚安时间'], ids = [];
  let titles = true;
  for (const n of names) { titles &&= ui.texts().includes(n); turn(); ids.push(saved()); if (n !== names[0]) snap(); ui.tap(254, 262); ui.run(100); }
  ok('调完音量松手，用新的音量说一声；别的转盘不出声', ui.said().filter(s => s === '嘿哟！').length === 1);
  ok('四个转盘能转、能保存，箭头挨个翻', titles && ids.join() === '0,4,1,2' && ui.texts().includes(names[0]), ids.join());
  const at = (deg) => [Math.cos, Math.sin].map(f => Math.round(180 + 149 * f(deg * Math.PI / 180))), slide = (from, to) => { for (let i = 0; i <= 12; i++) { ui.ex.ui_touch(...at(from + (to - from) * i / 12), 1); ui.run(33); } ui.ex.ui_touch(...at(to), 0); ui.run(100); };
  const spoken = ui.said().length;
  slide(270, 150); snap();
  ok('音量转到头是静音，松手也不出声', did('setting').endsWith('0,0') && ui.texts().includes('静音') && ui.said().length === spoken, did('setting').split('|').at(-1));
  slide(150, 390);
  ok('转到另一头是 100', did('setting').endsWith('0,100') && ui.texts().includes('%') && ui.said().length === spoken + 1, did('setting').split('|').at(-1));
  ui.tap(106, 262); ui.run(100);
  ok('左箭头往回翻', ui.texts().includes(names[3]));
  ui.tap(...HOME); ui.run(200);
  ok('在小页里点小伙伴，回到那一圈', ui.app() === 'parent' && ui.texts().includes('网络'));

  open(ui, '伙伴'); snap(); ui.tap(180, 172); ui.run(900); snap();
  ok('家长可以换小伙伴，并通知固件保存', did('setting').split('|').includes('3,1'));
  ui.tap(180, 230); ui.run(200); snap(); ui.ex.ui_open(0); ui.run(900); ui.ex.ui_voice(3); ui.says('你好呀'); ui.run(400); const hush = !ui.texts().includes('你好呀');
  ui.ex.ui_voice(0); ui.run(300); enter(ui); open(ui, '伙伴'); ui.tap(180, 230); ui.run(200); ui.ex.ui_open(0); ui.run(900); ui.ex.ui_voice(3); ui.says('你好呀'); ui.run(400);
  ok('家长可以关掉聊天的文字，再打开又有了', hush && ui.texts().includes('你好呀') && did('setting').endsWith('5,0|5,1'));
  ui.ex.ui_voice(0); ui.run(300); enter(ui); open(ui, '伙伴');
  ui.tap(...HOME); ui.run(200);

  open(ui, '网络'); snap();
  ok('看得到连着哪个 Wi-Fi', ui.texts().includes('Home-5G') && ui.texts().includes('已连上 信号好'));
  ui.ex.ui_offline(1); ui.run(100);
  ok('连上了 Wi-Fi 却上不了网，也看得出来', ui.texts().includes('已连上 正在等网络回应'));
  ui.ex.ui_offline(0); ui.run(100);
  ui.tap(180, 216); ui.run(300); snap(); ui.run(1500); snap();
  ok('换 Wi-Fi：二维码扫得出来，是玩具的热点', did('wifi_setup') === '1' && qr(ui) === 'WIFI:T:nopass;S:Xiaozhi-1234;;', qr(ui));
  ui.tap(...HOME); ui.run(1300); snap();
  ok('不换了就连回原来的', did('wifi_setup') === '1|0' && ui.app() === 'parent' && ui.texts().includes('Home-5G'));
  ui.tap(...HOME); ui.run(200);

  open(ui, '内容'); snap(); ui.run(1500); snap();
  ok('传内容：二维码扫得出来，带着口令', did('transfer') === '1' && qr(ui) === 'http://192.168.1.23/?k=4071' && ui.texts().includes('4071'), qr(ui));
  ui.run(10000); snap();
  ok('手机传了几个，屏幕上看得到', ui.texts().split('\n').includes('3'));
  ui.tap(...HOME); ui.run(200);
  ok('离开就关掉传内容的网页', did('transfer') === '1|0');
  open(ui, '声音'); ui.tap(...HOME); ui.run(200); open(ui, '内容'); ui.run(700);
  ok('第二次打开也正常，个数从头数', did('transfer') === '1|0|1' && ui.texts().split('\n').includes('0') && !!qr(ui));
  ui.ex.ui_no_card(); ui.run(100); snap();
  ok('没插存储卡时说清楚', ui.texts().includes('没有存储卡'));
  ui.tap(...HOME); ui.run(200);
  const version = readFileSync(new URL('../ui/version.h', import.meta.url), 'utf8').match(/GUOGUO_VERSION "(.+)"/)[1], says = () => ui.texts().split('\n').join(' ');
  ui.ex.ui_own(3); open(ui, '关于'); ui.run(200); snap();
  ok('关于：看得到版本号、日期、小智版本、存储卡和网络地址', ['果果 ' + version, '2026-12-29 18:30', '2.6.1', '还能放 29.1 GB', '故事 3 照片 3', '192.168.1.23'].every(s => says().includes(s)), says());
  ui.tap(...HOME); ui.run(200); ui.ex.ui_own(0);
  ui.ex.ui_status(-1, 0, -1, 0); ui.run(1100); snap();
  ok('读不到电量和时间也不乱显示', !/\d/.test(ui.texts()), ui.texts().replace(/\n/g, ' '));
  open(ui, '内容'); snap();
  ok('没连上网时，先请大人去连网', ui.texts().includes('还没连上网') && did('transfer') === '1|0|1|0');
  ui.tap(...HOME); ui.run(200); open(ui, '关于'); ui.run(200); snap();
  ok('没插卡、没连网，关于里也写清楚', says().includes('没有插') && says().includes('没连上网'), says());
  ui.tap(...HOME); ui.run(200); ui.ex.ui_bedtime(1); ui.run(900);
  ok('大人正在设置时，到了晚安时间也不赶他走', ui.app() === 'parent');
  ui.tap(...HOME); ui.run(900);
  for (const theme of [0, 2]) {
    const u = await boot(); u.run(100); u.ex.ui_theme(theme); u.run(900); enter(u); u.run(200);
    open(u, '网络'); u.tap(180, 216); u.run(1800); shots.push(u.rgb()); u.tap(...HOME); u.run(1300); u.tap(...HOME); u.run(200);
    open(u, '内容'); u.run(3200); shots.push(u.rgb());
  }
  sheet(dir + '4-parent.png', shots, 6);
}

// ---------- 4b. 晚安、时间到、快没电 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb());
  ui.run(100); ui.ex.ui_theme(1); ui.run(900);
  ui.ex.ui_bedtime(1); ui.run(1500); snap(); ui.swipe(-190); snap(); ui.swipe(-190); ui.run(100);
  ok('晚安时间只剩小伙伴和故事', ui.ex.ui_open(2) === 0 && ui.ex.ui_open(4) === 0 && ui.said().slice(-2).join('|') === '听故事|我是小蓝猫，点点我，跟我说话吧');
  ui.ex.ui_bedtime(0); ui.run(900); ui.ex.ui_time_up(1); ui.run(1500);
  ok('时间到了打不开别的应用', ui.ex.ui_open(1) === 0 && ui.app() === 'home');
  ui.ex.ui_time_up(0); ui.run(900);
  const hungry = () => ui.said().filter(s => s.includes('肚子饿')).length;
  ui.ex.ui_status(14, 0, 600, 3); ui.run(3000); snap(); const h1 = hungry();
  ui.ex.ui_status(4, 0, 600, 3); ui.run(3000); const h2 = hungry();
  ok('快没电时说一声，不反复催', h1 === 1 && h2 === 2);
  ui.swipe(-190); snap(); ui.swipe(190);
  ui.ex.ui_status(6, 1, 600, 3); ui.run(1100); snap();
  sheet(dir + '4-night-battery.png', shots);
}

// ---------- 4c. 没人玩就睡觉 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb()), talks = () => count(ui, 'talk'), near = (a, b) => Math.abs(a - b) <= 2;
  const rest = () => ui.log.filter(l => l[0] === 'rest').at(-1)?.[1] ?? 0;      // 0 醒着，1 调暗，2 睡着，3 关屏幕
  const until = (s) => { let t = 0; for (; rest() < s && t < 1500; t++) ui.skip(1); return t; };      // 过了几秒才到这一步
  const poke = () => { ui.tap(180, 200); ui.run(700); };
  ui.run(100);
  const dim = until(1); ui.tap(180, 200); ui.run(100);
  ok('90 秒没人碰就调暗；碰一下变亮，这一下照常有用', near(dim, 90) && rest() === 0 && talks() === 1, `${dim} 秒`);
  const sleep = until(2); ui.run(700); snap(); const off = until(3);
  ok('5 分钟没人玩就睡着，再过几秒关屏幕', near(sleep, 300) && near(off, 7), `${sleep} 秒，${off} 秒`);
  ok('屏幕关着的时候什么也不画', ui.skip(600) === 0);
  ui.ex.ui_touch(180, 200, 1); ui.run(66); const quick = rest() === 0; ui.run(600); snap(); ui.ex.ui_touch(180, 200, 0); ui.run(1500); snap();
  ok('碰一下就醒，这一下不算点了小伙伴', quick && talks() === 1 && ui.app() === 'home');
  const again = until(2); ui.run(700); snap();
  ok('碰醒了却没人接着玩，1 分钟就睡回去', near(again, 58), `${again} 秒`);
  const lift = () => { ui.ex.ui_picked_up(); ui.run(700); }, off1 = ui.ex.ui_ignored() === 1;
  until(3); lift(); const up = rest(), at = ui.app(); snap(); ui.skip(30); lift(); const alone = 31 + until(2);      // 亮着时又动了一下，不算有人玩
  ok('拿起来就醒；没人接着玩，也是 1 分钟就睡回去', off1 && up === 0 && at === 'home' && near(alone, 59) && ui.ex.ui_ignored() === 1, `${alone} 秒`);
  poke(); ui.run(600); ui.tap(180, 200); until(1); lift(); const lit = rest(), rested = until(2);
  ok('屏幕暗了，拿起来就变亮，重新等 5 分钟', lit === 0 && near(rested, 299) && ui.ex.ui_ignored() === 0, `${rested} 秒`);
  poke(); ui.run(600); ui.tap(180, 200); until(2); ui.run(100); ui.tap(180, 200); ui.run(500); snap();
  ok('正要睡着时碰它，马上醒过来', rest() === 0);
  ui.run(600); const n0 = talks(); ui.tap(180, 200); const played = until(2);
  ok('醒来接着玩了，就还是 5 分钟', talks() === n0 + 1 && near(played, 300), `${played} 秒`);

  poke(); ui.ex.ui_open(1); ui.run(1000); ui.skip(60); ui.tap(180, 150); const told = until(1); until(2); ui.run(700);
  ok('讲故事时不调暗，讲完才开始算；睡着就回到桌面', near(told, 114) && ui.app() === 'home', `${told} 秒`);
  poke(); ui.ex.ui_open(4); ui.run(1000); const show = until(1), end = until(2);
  ok('放动画时不调暗，可是十分钟没人碰，就当没人在看', near(show, 689) && near(end, 210), `${show} 秒，${end} 秒`);
  poke(); ui.ex.ui_voice(1); ui.skip(400); const chat = rest(); ui.ex.ui_voice(0); ui.run(300);
  for (let i = 0; i < 400; i++) { ui.ex.ui_in_use(); ui.skip(1); }
  ok('聊着天、手机传着照片，都不会睡', chat === 0 && rest() === 0);
  until(3); ui.ex.ui_voice(2); ui.run(700); snap();
  ok('屏幕关着也能喊醒', rest() === 0 && ui.texts().includes('等我一下'));
  const t0 = talks(); ui.ex.ui_offline(1); ui.run(400); snap();
  ok('等着它回答时断网了，就不等了，告诉孩子', count(ui, 'hang_up') === 1 && ui.said().at(-1).includes('连不上网') && talks() === t0);
  ui.ex.ui_offline(0); ui.run(9000);

  enter(ui); open(ui, '内容'); ui.run(1500); const adult = until(2); ui.run(700);
  ok('家长设置忘了关，十分钟后也去睡觉，传内容的网页跟着关掉', near(adult, 599) && ui.app() === 'home' && ui.log.filter(l => l[0] === 'transfer').at(-1)[1] === 0, `${adult} 秒`);
  poke(); ui.ex.ui_code(1); ui.run(100); const code = until(2); ui.run(700); const hid = !ui.texts().includes('580316'); poke(); snap();
  ok('等大人来激活时多等一会儿；睡着就收起来，醒了还在', near(code, 600) && hid && ui.texts().includes('580316'), `${code} 秒`);
  ui.ex.ui_code(0); ui.tap(180, 200); until(3); ui.ex.ui_code(1); ui.ex.ui_status(9, 0, 600, 3); ui.skip(5);
  const hush = !ui.texts().includes('580316') && !ui.said().some(s => s.includes('肚子饿')) && rest() === 3; poke(); ui.run(1000);
  ok('睡着时不亮屏、不说话，醒了再告诉大人', hush && ui.texts().includes('580316') && ui.said().at(-1).includes('肚子饿'));
  ui.ex.ui_code(0); ui.ex.ui_status(82, 0, 600, 3); ui.run(1100);

  ui.ex.ui_bedtime(1); ui.run(900); ui.tap(180, 200); const late = until(2); poke(); snap();
  ui.ex.ui_bedtime(0); ui.run(900); ui.ex.ui_time_up(1); ui.run(900); ui.tap(180, 200); const enough = until(2);
  ok('晚安时间、今天玩够了，1 分钟就睡', near(late, 60) && near(enough, 60), `${late} 秒，${enough} 秒`);
  until(3); lift(); const full = rest(); ui.ex.ui_time_up(0); ui.ex.ui_bedtime(1); ui.run(900); lift(); const night = rest(); ui.ex.ui_bedtime(0); ui.run(900); ui.ex.ui_time_up(1); ui.run(900);
  ok('晚安时间、今天玩够了，拿起来不醒', full === 3 && night === 3);
  const called = () => { const n = ui.said().length, yes = ui.ex.ui_called(); ui.run(700); return [yes, ui.said().slice(n).join()].join(':'); }, tired = '0:我困啦，明天再来找我玩吧';
  const deaf = called(); poke(); const answer = called(); snap(); ui.ex.ui_time_up(0); ui.ex.ui_bedtime(1); ui.run(900); const story = called(); until(3); const hush2 = called(), off2 = rest(); ui.ex.ui_bedtime(0); ui.run(900); const day = called(); ui.ex.ui_time_up(1); ui.run(900);
  ok('喊它的名字：今天玩够了只说明天再来；晚安时间睡着了就不理，醒着还能聊', deaf === '0:' && answer === tired && story === '1:' && hush2 === '0:' && off2 === 3 && day === '1:', [deaf, answer, story, hush2, off2, day].join(' '));
  ui.ex.ui_time_up(0); ui.run(900); const dark = rest(); poke(); snap();
  ok('睡着时过了半夜，不会自己亮起来；醒来又能玩了', dark === 3 && ui.ex.ui_open(1) === 1);
  ui.run(1000); ui.ex.ui_open(0); ui.run(1000);
  for (const t of [1, 2]) { ui.ex.ui_theme(t); ui.run(900); until(2); ui.run(700); snap(); poke(); snap(); }
  const nap = () => { until(3); poke(); ui.run(1500); }; nap(); nap(); const mem = ui.ex.ui_mem_used();
  for (let i = 0; i < 20; i++) nap();
  ok('睡睡醒醒 20 次，内存不增长', Math.abs(ui.ex.ui_mem_used() - mem) < 1024, `变化 ${ui.ex.ui_mem_used() - mem} 字节`);
  sheet(dir + '4-sleep.png', shots);
}

// ---------- 5. 换角色、断网、给大人看的提示 ----------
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
  ok('每个角色都会自我介绍', [1, 0, 2, 0].every(k => { const a = ui.said().at(-1); ui.ex.ui_theme(k); ui.run(900); ui.swipe(-190); ui.swipe(190); return a !== ui.said().at(-1) && ui.said().at(-1).startsWith('我是' + ['小草莓', '小蓝猫', '小兔子'][k]); }));
  const talks = () => ui.log.filter(l => l[0] === 'talk').length, t0 = talks();
  ui.ex.ui_offline(1); ui.tap(180, 200); ui.run(300);
  ok('断网时点它，会提议离线玩法', talks() === t0 && ui.said().at(-1).includes('连不上网'));
  ui.ex.ui_offline(0);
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

// ---------- 5b. 内容：自带的，加上家长放的 ----------
{
  const ui = await boot(), shots = [], snap = () => shots.push(ui.rgb()), since = (n) => ui.said().slice(n).filter(Boolean);
  ui.run(100);
  const list = (app, n) => { ui.ex.ui_open(app); ui.run(1000); const k = ui.said().length - 1; for (let i = 0; i < n; i++) { snap(); ui.swipe(-190); if (app === 4) ui.run(2600); } return since(k); };
  ok('空卡也有三个故事', list(1, 3).join('|') === '小兔子的月亮灯|小猪盖房子|小青蛙学唱歌|小兔子的月亮灯', since(0).join('、'));
  ok('空卡也有三张照片', list(3, 3).join('|').endsWith('生日快乐|海边堆城堡|窗边的橘猫'));
  for (let i = 0; i < 3; i++) { ui.tap(180, 150, 3400); ui.run(4500); snap(); ui.swipe(-190); }      // 按住 3 秒，完整的一张
  ui.ex.ui_open(4); ui.run(2500);
  const same = () => { const f = ui.rgb(); ui.run(500); return f.equals(ui.rgb()); };
  ok('空卡也有动画在动', !same());
  ui.tap(180, 150); ui.run(200);
  ok('动画能点停，再点接着放', same() && (ui.tap(180, 150), ui.run(200), !same()));
  ui.ex.ui_own(2);
  ok('家长放的故事排在前面，自带的接在后面', list(1, 5).join('|') === '自己放的故事 1|自己放的故事 2|小兔子的月亮灯|小猪盖房子|小青蛙学唱歌|自己放的故事 1');
  ok('家长放了照片，就只看自己家的', list(3, 2).join('|').endsWith('自己放的照片 2|自己放的照片 1'));
  ui.ex.ui_own(5); ui.ex.ui_open(1); ui.run(1000); ui.ex.ui_open(3); ui.run(1000); ui.swipe(190); ui.ex.ui_own(0); ui.swipe(-190); ui.swipe(190); ui.tap(180, 180, 3400); ui.run(500);
  ok('正看着的时候照片变少了，也不会出错', ui.app() === 'album' && ui.said().at(-1) === '生日快乐', ui.said().at(-1));
  sheet(dir + '5-content.png', shots, 6);
}

// ---------- 6. 内存和重绘量 ----------
{
  const ui = await boot(), QSPI = 40e6;      // 80 MHz × 4 线，理论每秒 40 MB
  ui.run(1000);
  const lap = () => { for (const a of [1, 6, 2, 3, 4, 5, 0]) { ui.ex.ui_open(a); ui.run(1600); if (a !== 2 && a) ui.swipe(-190); ui.run(1800); } };
  lap(); lap();
  const m0 = ui.ex.ui_mem_used();
  for (let i = 0; i < 10; i++) lap();
  const grow = ui.ex.ui_mem_used() - m0;
  ok('来回切换 70 次应用，内存不增长', Math.abs(grow) < 1024, `变化 ${grow} 字节；当前 ${kb(ui.ex.ui_mem_used())}，峰值 ${kb(ui.ex.ui_mem_peak())}`);
  // 图片用到才解开。换遍角色、走遍应用，总量也不能超过上限；丢掉再解开的图要和原来一样
  const face = () => { ui.ex.ui_open(3); ui.run(1500); return ui.rgb(); }, f0 = face();
  for (const t of [1, 2, 0, 1, 2, 0]) { ui.ex.ui_theme(t); ui.run(1000); ui.ex.ui_bedtime(1); ui.run(1000); ui.ex.ui_bedtime(0); ui.run(1000); lap(); }
  const mb = (n) => (n / 1048576).toFixed(2) + ' MB';
  ok('图片内存不超过 4.5 MB：插画 4 MB，加上正在看的两张照片', ui.ex.ui_art_peak() <= 4.5 * 1048576, `当前 ${mb(ui.ex.ui_art_used())}，峰值 ${mb(ui.ex.ui_art_peak())}`);
  ok('丢掉又重新解开的图没有变样', face().equals(f0));
  // 板子上能给图片用的内存时多时少。不够时照片和插画互相让位，画面不能缺东西
  const tour = async (limit) => { const u = await boot(), out = []; if (limit) u.ex.ui_art_limit(limit); u.run(1000); for (const t of [0, 1, 2]) { u.ex.ui_theme(t); u.run(1000); for (const a of [3, 1, 6, 5, 4, 2, 0]) { u.ex.ui_open(a); u.run(1500); out.push(u.rgb()); if (a !== 2 && a !== 5) { u.swipe(-190); u.run(1500); out.push(u.rgb()); } } } return [out, u.ex.ui_art_peak()]; };
  const [[roomy], [tight, top]] = await Promise.all([tour(0), tour(2 * 1048576)]);
  ok('图片内存只有 2 MB 时，画面也和平时一样', top <= 2 * 1048576 && tight.every((f, i) => f.equals(roomy[i])), `${tight.length} 个画面，峰值 ${mb(top)}`);
  ui.ex.ui_open(0); ui.run(1500);
  const talking = (t) => ui.ex.ui_level(20 + (t * 37) % 80);
  const cost = (name, setup, ms, limit, act) => {
    setup(); const px = []; for (let t = 0; t < ms; t += 99) { act?.(t); px.push(...ui.run(99)); } const avg = px.reduce((a, b) => a + b, 0) / px.length;
    ok(`${name}重绘量`, avg / 129600 < limit, `平均每帧 ${(avg / 1296).toFixed(0)}% 屏，光传输约 ${(avg * 2 / QSPI * 1000).toFixed(1)} 毫秒（上限 ${limit * 100}%）`);
  };
  cost('小伙伴待机', () => ui.run(600), 4000, 0.15);
  cost('小伙伴听', () => { ui.ex.ui_voice(1); ui.ex.ui_level(70); ui.run(300); }, 2000, 0.35, talking);
  cost('小伙伴边说边写字', () => { ui.ex.ui_voice(3); ui.ex.ui_level(70); ui.says('从前有一只小兔子，它住在一座圆圆的小山上，每天晚上都要看着月亮睡觉。'); ui.run(300); }, 6000, 0.25, talking);
  cost('戳泡泡', () => { ui.ex.ui_voice(0); ui.ex.ui_open(2); ui.run(1200); }, 3000, 0.8);
  const AT = [[180, 104], [250, 57], [308, 126], [180, 232], [104, 193], [52, 126], [110, 57]], hit = (t) => { const n = t / 99; ui.ex.ui_touch(...AT[(n / 3 | 0) % 7], n % 3 ? 0 : 1); };
  cost('点星星，一秒点三下', () => { ui.ex.ui_open(6); ui.run(1800); }, 2000, 0.4, hit);
  cost('连成一幅画', () => {}, 7000, 0.4);
  cost('拔萝卜', () => { ui.ex.ui_open(5); ui.run(1800); }, 3000, 0.3);
  cost('听故事', () => { ui.ex.ui_open(1); ui.run(1200); ui.tap(180, 150); ui.run(900); }, 3000, 0.3);
  cost('看着照片听它说话', () => { ui.ex.ui_voice(0); ui.ex.ui_open(3); ui.run(6000); ui.ex.ui_voice(3); ui.says('从前有一只小兔子，它住在一座圆圆的小山上，每天晚上都要看着月亮睡觉。'); ui.run(500); }, 6000, 0.25, talking);
}

// ---------- 7. 念出来的每句话，板子的语音包里都要有录音 ----------
{
  const file = new URL('../build/voice.bin', import.meta.url), own = /^自己放的|^这里会播放你放进来的/;
  const fnv = (s) => new TextEncoder().encode(s).reduce((h, b) => Math.imul(h ^ b, 16777619) >>> 0, 2166136261), said = new Set(all.flatMap(ui => ui.said()).filter(s => s && !own.test(s)));
  if (existsSync(file)) {
    const pack = readFileSync(file), have = new Set(Array.from({ length: pack.readUInt32LE(4) }, (_, i) => pack.readUInt32LE(8 + i * 12))), missing = [...said].filter(s => !have.has(fnv(s)));
    ok('念过的每句话都有录音', !missing.length, missing.join('、') || `${said.size} 句`);
  } else console.log('跳过  没有 build/voice.bin，先运行 python tools/voice.py');
}
console.log(bad ? `\n${bad} 项没通过` : '\n全部通过。截图在 build/shots/，改完界面一定要打开看。');
process.exit(bad ? 1 : 0);
