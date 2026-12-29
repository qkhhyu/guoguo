"""把固件里的纯逻辑函数原样取出，在电脑上编译运行，和 tools/sdcard.py 对照。python tools/hosttest.py"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import sdcard  # noqa: E402


def func(file, start):
    """按大括号配对取出一个函数"""
    s = (ROOT / file).read_text('utf-8')
    i = s.index(start)
    depth, j = 0, s.index('{', i)
    while True:
        depth += {'{': 1, '}': -1}.get(s[j], 0)
        j += 1
        if depth == 0:
            return s[i:j]


code = '''#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
struct Content { static constexpr const char* kRoot = "/sdcard"; static std::string Title(const std::string&); };
struct MediaPlayer { static std::string PromptPath(const std::string&); };
''' + func('firmware/board/media_player.cc', 'std::string MediaPlayer::PromptPath') + '\n' + func('firmware/board/content.cc', 'std::string Content::Title') + '\n' \
    + func('firmware/board/guoguo_display.cc', 'static std::string SixDigits') + '''
int main() {
    char line[1024];
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\\n")] = 0;
        std::string s = line + 2;
        std::string r = line[0] == 'P' ? MediaPlayer::PromptPath(s) : line[0] == 'T' ? Content::Title(s) : SixDigits(s.c_str());
        printf("%s\\n", r.c_str());
    }
}
'''
out = ROOT / 'build/hosttest'
out.mkdir(parents=True, exist_ok=True)
(out / 'a.cc').write_text(code, 'utf-8')
zig, cache = ROOT / '.deps/zig/ziglang/zig.exe', str(ROOT / '.deps/zig-cache')
import os  # noqa: E402
subprocess.run([str(zig), 'c++', '-std=c++20', '-O1', str(out / 'a.cc'), '-o', str(out / 'a.exe')], check=True,
               env={**os.environ, 'ZIG_GLOBAL_CACHE_DIR': cache, 'ZIG_LOCAL_CACHE_DIR': cache})

phrases = sdcard.ui_phrases()
cases = [('P', p, f'/sdcard/guoguo/say/{sdcard.fnv1a(p)}') for p in phrases]
for name in ('01 小兔子的月亮灯', '海边', '3', '12-34 海边', '2024 夏天', '...'):
    cases.append(('T', f'/sdcard/stories/{name}.mp3', sdcard.title(name)))
cases += [('D', '请登录控制台，输入验证码 580316', '580316'), ('D', '1234567 不是', ''), ('D', '580316', '580316'), ('D', '没有数字', ''), ('D', '12345 然后 654321。', '654321')]
r = subprocess.run([str(out / 'a.exe')], input='\n'.join(f'{k} {t}' for k, t, _ in cases).encode(), capture_output=True, check=True)
got = r.stdout.decode('utf-8').splitlines()
bad = [(t, w, g) for (_, t, w), g in zip(cases, got) if w != g]
for t, w, g in bad:
    print(f'失败  {t!r}: 应为 {w!r}，固件算出 {g!r}')
missing = [p for p in phrases if not list((ROOT / 'build/sdcard/guoguo/say').glob(sdcard.fnv1a(p) + '.*'))]
print(f'{len(cases) - len(bad)}/{len(cases)} 项一致；缺录音 {len(missing)} 句 {missing[:5]}')
sys.exit(1 if bad or len(got) != len(cases) else 0)
