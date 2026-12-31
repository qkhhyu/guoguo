// 构建固件：node tools/firmware.mjs
// 1. 取固定版本的小智源码到 .deps/xiaozhi（只在第一次）
// 2. 把 firmware/board、ui、字库和图包放进去，登记成一个新板型。小智自己的代码只改下面 patch() 列出的几处
// 3. 用 ESP-IDF 6.1.1 编译。只编译，不烧录
// 选项：--prepare 只做前两步。改完代码想快速查错，用 node tools/syntax.mjs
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
patch('main/CMakeLists.txt', [
  ['elseif(CONFIG_BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B)\n', `elseif(CONFIG_BOARD_TYPE_GUOGUO_185B)
    set(BOARD_DIR "guoguo/guoguo-185b")
    set(BUILTIN_TEXT_FONT font_noto_sans_basic_20_4)
    set(BUILTIN_ICON_FONT font_material_symbols_20_4)
elseif(CONFIG_BOARD_TYPE_WAVESHARE_ESP32_S3_TOUCH_LCD_1_85B)\n`],
  // 存出错现场的部件。不能写在上面那种只管一块板的条件里：那时小智已经挑完要带哪些部件了
  ['    list(APPEND MAIN_PRIV_REQUIRES_EXTRA esp_driver_usb_serial_jtag)\n', '    list(APPEND MAIN_PRIV_REQUIRES_EXTRA esp_driver_usb_serial_jtag espcoredump)\n'],
  ['# 九川 ESP32-S3 板载 TF 卡走 SDMMC 1-bit 模式\n', `if(CONFIG_BOARD_TYPE_GUOGUO_185B)
    list(APPEND MAIN_PRIV_REQUIRES_EXTRA esp_driver_sdmmc sdmmc)
endif()
# 九川 ESP32-S3 板载 TF 卡走 SDMMC 1-bit 模式\n`],
  ['partition_table_get_partition_info(size "--partition-name assets" "size")\n', `if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include("\${CMAKE_CURRENT_SOURCE_DIR}/boards/\${BOARD_DIR}/board.cmake" OPTIONAL)
endif()
partition_table_get_partition_info(size "--partition-name assets" "size")\n`],
  // 我们有自己的字库，不带小智那份 1.3 MB 的，它的分区已经让出来了
  ['    if(BUILTIN_TEXT_FONT)\n        list(APPEND BUILD_ARGS "--builtin_text_font"', '    if(BUILTIN_TEXT_FONT AND NOT CONFIG_BOARD_TYPE_GUOGUO_185B)\n        list(APPEND BUILD_ARGS "--builtin_text_font"'],
]);
patch('main/audio/codecs/box_audio_codec.h', [['class BoxAudioCodec : public AudioCodec {\nprivate:', 'class BoxAudioCodec : public AudioCodec {\nprotected:']]);      // 我们要自己定音量怎么换算
patch('main/application.cc', [      // 开机时连上网、连不上服务器，都不用响一声：现在每次睡醒都要重新连，孩子可能正听着故事，夜里不小心碰到它也会响
  ['    if (!has_error) {\n        Schedule([this]() {\n            // Play the success sound to indicate the device is ready\n            audio_service_.PlaySound(Lang::Sounds::OGG_SUCCESS);\n        });\n    }\n', ''],
  ['Alert(Lang::Strings::ERROR, buffer, "cloud_off", Lang::Sounds::OGG_EXCLAMATION);', 'Alert(Lang::Strings::ERROR, buffer, "cloud_off");'],
  // 听见像是有人喊它，先问一声要不要理。模型自己报的是拼音，服务器要汉字
  ['    auto wake_word = audio_service_.GetLastWakeWord();\n    ESP_LOGI(TAG, "Wake word detected: %s (state: %d)", wake_word.c_str(), (int)state);\n',
    '    const std::string wake_word = CONFIG_WAKE_WORD_DISPLAY_NAME;\n    ESP_LOGI(TAG, "Wake word detected: %s (state: %d)", wake_word.c_str(), (int)state);\n    extern bool GuoguoCalled();\n    if (!GuoguoCalled()) {\n        audio_service_.EnableWakeWordDetection(true);\n        return;\n    }\n'],
]);
patch('main/audio/engines/afe_audio_engine.cc', [
  // 有多像才算喊它。越高越不容易认错，也越容易喊不应，怎么定的见 docs/architecture.md
  ['    afe_iface_->print_pipeline(afe_data_);\n', '    afe_iface_->print_pipeline(afe_data_);\n    afe_iface_->set_wakenet_threshold(afe_data_, 1, 0.65f);\n'],
  // 任务自己删掉自己时，里面的数组不会还，每喊一次漏 2 KB。小智 2.7.0 里修了
  ['            ESP_LOGI(TAG, "Encoded wake word into %d packets in %ld ms", packets,', '            std::vector<int16_t>().swap(input);\n            ESP_LOGI(TAG, "Encoded wake word into %d packets in %ld ms", packets,'],
]);
patch('main/boards/common/portal_settings.cc', [      // 什么时候睡觉由 ui/rest.c 决定，不让家长在换 Wi-Fi 的网页上看到没有用的设置
  ['    groups.push_back(SleepGroup());\n', '    static_cast<void>(SleepGroup);\n'],
]);
patch('main/assets.cc', [      // 也不用服务器把每个字的图形跟着文字发过来，省流量和内存
  ['.glyph_push = true,\n        .bundle = NOTO_FONT_BUNDLE_ID,', '.glyph_push = false,\n        .bundle = NOTO_FONT_BUNDLE_ID,'],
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
run('python', ['-X', 'utf8', at('tools/voice.py')]);
run(process.execPath, [at('tools/web.mjs'), '--pack']);
mkdirSync(BOARD, { recursive: true });
const wanted = new Map();
for (const [dir, ext] of [['firmware/board', /./], ['ui', /\.[ch]$/], ['build/fonts', /\.c$/], ['build/web', /\.h$/]])
  for (const f of readdirSync(at(dir))) if (ext.test(f)) wanted.set(f, at(dir, f));
for (const f of ['font.bin', 'art.bin', 'voice.bin']) wanted.set(f, at('build', f));
// “关于”里的日期：哪个文件变了才换成现在，没变就还是同一版
const sum = createHash('sha256').update(readFileSync(at('tools/firmware.mjs'))), built = at('build/built.h');
for (const [f, src] of wanted) sum.update(f).update(readFileSync(src));
const id = sum.digest('hex'), now = new Date(Date.now() - new Date().getTimezoneOffset() * 60000).toISOString().slice(0, 16).replace('T', ' ');
if (!existsSync(built) || !readFileSync(built, 'utf8').includes(id)) writeFileSync(built, `// ${id}\n#pragma once\n#define GUOGUO_BUILT "${now}"\n`);
wanted.set('built.h', built);
for (const f of readdirSync(BOARD)) if (!wanted.has(f)) rmSync(join(BOARD, f));
for (const [f, src] of wanted) {      // 内容没变就不动，避免无谓的重新编译
  const dst = join(BOARD, f), data = readFileSync(src);
  if (!existsSync(dst) || !readFileSync(dst).equals(data)) writeFileSync(dst, data);
}
console.log(`板型已就绪：${wanted.size} 个文件`);
if (process.argv.includes('--prepare')) process.exit(0);

// ---------- 3. 编译 ----------
// 依赖库多是 C，每个进程几十 MB；主程序是 C++，每个几百 MB。分两段限制并行，免得耗尽电脑内存
const roomy = freemem() > 10 * 1024 ** 3, jobsC = process.env.JOBS || (roomy ? 10 : 5), jobsCxx = process.env.JOBS || (roomy ? 6 : 2);
const env = { ...process.env, IDF_TOOLS_PATH: IDF_TOOLS, PYTHONUTF8: '1', IDF_COMPONENT_CACHE_PATH: join(dirname(IDF), 'component-cache') };
delete env.MSYSTEM;
const idf = (...cmds) => run('powershell.exe', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-Command',
  `$ErrorActionPreference='Stop'; . '${join(IDF, 'export.ps1')}' | Out-Null; $ErrorActionPreference='Continue'; Set-Location '${XZ}'; ${cmds.map(c => `${c}; if ($LASTEXITCODE) { exit $LASTEXITCODE }`).join('; ')}`], { env });

// 借用小智的构建脚本完成配置（板型、语言、唤醒词），编译改由下面控制
const configure = `import sys
sys.path.insert(0, 'scripts')
import build as b
run = b._run_idf
b._run_idf = lambda *a, **k: None if a == ('build',) else run(*a, **k)
b.merge_bin = lambda *a, **k: None
b.main(['guoguo/guoguo-185b', '--name', 'guoguo-185b', '--language', 'zh-CN', '--wake-word', 'wn9l_nihaoxiaozhi_tts3'])
`;
writeFileSync(join(XZ, 'build-configure.py'), configure);
const stamp = join(XZ, 'build/guoguo-configured'), key = createHash('sha256').update([...wanted].filter(([f]) => /\.(json|csv|cmake)$/.test(f)).map(([, p]) => readFileSync(p, 'utf8')).join('') + [...wanted.keys()].join() + configure + ['main/CMakeLists.txt', 'main/Kconfig.projbuild'].map(f => readFileSync(join(XZ, f), 'utf8')).join('')).digest('hex');
if (process.argv.includes('--configured')) writeFileSync(stamp, key);      // 只在确认配置没变时用，跳过配置
if (!existsSync(join(XZ, 'build/build.ninja')) || !existsSync(stamp) || readFileSync(stamp, 'utf8') !== key) {      // 配置要好几分钟，没变就跳过
  idf('python build-configure.py');
  writeFileSync(stamp, key);
}
// lang_header：小智的语言头文件是编译途中生成的，并行少时会来不及，先生成
idf(`ninja -C build -j ${jobsC} cmake_object_order_depends_target___idf_main esp-idf/main/lang_header`, `ninja -C build -j ${jobsCxx} all`, 'idf.py merge-bin', 'idf.py size');

const size = readFileSync(join(XZ, 'build/xiaozhi.bin')).length, slot = 0x3f0000;
console.log(`\n固件 ${(size / 1048576).toFixed(2)} MB，占程序分区 ${(size / slot * 100).toFixed(0)}%。还没有烧录。`);
