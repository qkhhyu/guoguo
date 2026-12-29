// 构建固件：node tools/firmware.mjs
// 1. 取固定版本的小智源码到 .deps/xiaozhi（只在第一次）
// 2. 把 firmware/board、ui、字库和图包放进去，登记成一个新板型。小智自己的代码只改下面 patch() 列出的几处
// 3. 用 ESP-IDF 6.1.1 编译。只编译，不烧录
// 选项：--prepare 只做前两步
import { createHash } from 'node:crypto';
import { copyFileSync, existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { freemem } from 'node:os';
import { spawnSync } from 'node:child_process';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const VERSION = '2.6.1', SHA256 = '42f2f922a77b7c3cb0ea917ca98c4c1aba680f973ef5909c03108a5adae6cede';
const IDF = process.env.GUOGUO_IDF || 'E:\\Espressif\\esp-idf-v6.1.1', IDF_TOOLS = process.env.GUOGUO_IDF_TOOLS || 'E:\\Espressif\\tools-v6.1';
const root = join(dirname(fileURLToPath(import.meta.url)), '..'), at = (...p) => join(root, ...p);
const XZ = at('.deps/xiaozhi'), TGZ = at(`.deps/dl/xiaozhi-v${VERSION}.tar.gz`), BOARD = join(XZ, 'main/boards/guoguo/guoguo-185b');
const run = (cmd, args, opt = {}) => { const r = spawnSync(cmd, args, { stdio: 'inherit', cwd: root, ...opt }); if (r.status !== 0) { console.error(`失败：${cmd} ${args[0]}`); process.exit(1); } };

// ---------- 1. 小智源码 ----------
if (!existsSync(join(XZ, 'main/application.cc'))) {
  mkdirSync(at('.deps/dl'), { recursive: true });
  if (!existsSync(TGZ)) run('curl', ['-fL', '--retry', '5', '-o', TGZ, `https://codeload.github.com/78/xiaozhi-esp32/tar.gz/refs/tags/v${VERSION}`]);
  const got = createHash('sha256').update(readFileSync(TGZ)).digest('hex');
  if (got !== SHA256) { console.error(`小智源码校验不符，请删除后重试：${TGZ}`); process.exit(1); }
  mkdirSync(XZ, { recursive: true });
  run(process.platform === 'win32' ? join(process.env.SystemRoot, 'System32/tar.exe') : 'tar', ['-xzf', TGZ, '-C', XZ, '--strip-components=1']);
}

// ---------- 2. 登记板型 ----------
const write = (file, text) => { if (!existsSync(file) || readFileSync(file, 'utf8') !== text) writeFileSync(file, text); };
function patch(file, edits) {
  const path = join(XZ, file), orig = path + '.orig';
  if (!existsSync(orig)) copyFileSync(path, orig);
  let s = readFileSync(orig, 'utf8').replace(/\r\n/g, '\n');
  for (const [find, put] of edits) {
    if (s.split(find).length !== 2) { console.error(`${file} 里没有唯一匹配到：${find.slice(0, 80)}\n小智升级后需要更新 tools/firmware.mjs`); process.exit(1); }
    s = s.replace(find, () => put);
  }
  write(path, s);
}
// 编译进程太多会耗尽内存，用 ninja 的任务池限制数量
patch('CMakeLists.txt', [['include($ENV{IDF_PATH}/tools/cmake/project.cmake)', `if(DEFINED ENV{GUOGUO_JOBS})
    set_property(GLOBAL PROPERTY JOB_POOLS compile=$ENV{GUOGUO_JOBS} link=1)
    set(CMAKE_JOB_POOL_COMPILE compile)
    set(CMAKE_JOB_POOL_LINK link)
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)`]]);
patch('main/CMakeLists.txt', [
  ['elseif(CONFIG_BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B)\n', `elseif(CONFIG_BOARD_TYPE_GUOGUO_185B)
    set(BOARD_DIR "guoguo/guoguo-185b")
    set(BUILTIN_TEXT_FONT font_noto_sans_basic_20_4)
    set(BUILTIN_ICON_FONT font_material_symbols_20_4)
elseif(CONFIG_BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B)\n`],
  ['partition_table_get_partition_info(size "--partition-name assets" "size")\n', `if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include("\${CMAKE_CURRENT_SOURCE_DIR}/boards/\${BOARD_DIR}/board.cmake" OPTIONAL)
endif()
partition_table_get_partition_info(size "--partition-name assets" "size")\n`],
]);
patch('main/Kconfig.projbuild', [
  ['    config BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B\n', `    config BOARD_TYPE_GUOGUO_185B
        bool "Guoguo 1.85B (果果)"
        depends on IDF_TARGET_ESP32S3
    config BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B\n`],
  ['|| BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B ||', '|| BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B || BOARD_TYPE_GUOGUO_185B ||'],
]);

run(process.execPath, [at('tools/art.mjs')]);
run(process.execPath, [at('tools/fonts.mjs')]);
mkdirSync(BOARD, { recursive: true });
const wanted = new Map();
for (const [dir, ext] of [['firmware/board', /./], ['ui', /\.[ch]$/], ['build/fonts', /\.c$/]])
  for (const f of readdirSync(at(dir))) if (ext.test(f)) wanted.set(f, at(dir, f));
wanted.set('art-ui.bin', at('build/art-ui.bin'));
for (const f of readdirSync(BOARD)) if (!wanted.has(f)) rmSync(join(BOARD, f));
for (const [f, src] of wanted) {      // 内容没变就不动，避免无谓的重新编译
  const dst = join(BOARD, f), data = readFileSync(src);
  if (!existsSync(dst) || !readFileSync(dst).equals(data)) writeFileSync(dst, data);
}
console.log(`板型已就绪：${wanted.size} 个文件`);
if (process.argv.includes('--prepare')) process.exit(0);

// ---------- 3. 编译 ----------
const jobs = process.env.JOBS || (freemem() > 10 * 1024 ** 3 ? '8' : '3');
const env = { ...process.env, IDF_TOOLS_PATH: IDF_TOOLS, GUOGUO_JOBS: jobs, PYTHONUTF8: '1', IDF_COMPONENT_CACHE_PATH: join(dirname(IDF), 'component-cache') };
delete env.MSYSTEM;
const script = `$ErrorActionPreference='Stop'; . '${join(IDF, 'export.ps1')}' | Out-Null; $ErrorActionPreference='Continue'; Set-Location '${XZ}'; python scripts/build.py guoguo/guoguo-185b --name guoguo-185b --language zh-CN; exit $LASTEXITCODE`;
run('powershell.exe', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-Command', script], { env });

const bin = join(XZ, 'build/xiaozhi.bin'), size = readFileSync(bin).length, slot = 0x3f0000;
console.log(`\n固件 ${(size / 1048576).toFixed(2)} MB，占程序分区 ${(size / slot * 100).toFixed(0)}%。还没有烧录。`);
