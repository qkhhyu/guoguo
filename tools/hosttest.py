"""把固件里不碰硬件的函数原样取出，在电脑上编译运行，和 Python 算的对照。python tools/hosttest.py"""
import array
import datetime
import math
import os
import random
import re
import struct
import subprocess
import sys
from pathlib import Path
from urllib.parse import quote

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import sdcard  # noqa: E402
import voice  # noqa: E402

BOARD = ROOT / 'firmware/board'


def func(file, start):
    """按大括号配对取出一个函数或结构体"""
    s = (BOARD / file).read_text('utf-8')
    i = s.index(start)
    depth, j = 0, s.index('{', i)
    while True:
        depth += {'{': 1, '}': -1}.get(s[j], 0)
        j += 1
        if depth == 0:
            return s[i:j] + (';' if start.startswith('struct') else '') + '\n'


# 每行一个用例：函数的代号，空格，参数。字节用十六进制写
code = '''#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
struct Content { static std::string Title(const std::string&); };
struct MediaPlayer { static uint32_t Hash(const std::string&); };
struct Transfer { static std::string Decode(const std::string&); static bool Allowed(const std::string&); static std::string Quote(const std::string&); };
struct Sensors { static int64_t ToSeconds(const uint8_t bcd[7]); static void FromSeconds(int64_t utc, uint8_t bcd[7]); static int Percent(int gauge, int millivolts); };
''' + ''.join(func(*f) for f in (
    ('media_player.cc', 'struct Adpcm'), ('media_player.cc', 'uint32_t MediaPlayer::Hash'), ('content.cc', 'std::string Content::Title'), ('content.cc', 'static void Dither'), ('guoguo_display.cc', 'static std::string SixDigits'), ('guoguo_display.h', 'struct ChatWatch'),
    ('transfer.cc', 'std::string Transfer::Decode'), ('transfer.cc', 'bool Transfer::Allowed'), ('transfer.cc', 'std::string Transfer::Quote'),
    ('sensors.cc', 'int64_t Sensors::ToSeconds'), ('sensors.cc', 'void Sensors::FromSeconds'), ('sensors.cc', 'int Sensors::Percent'))) + '''
static std::string Bytes(const char* s) { std::string out; for (; s[0] && s[1]; s += 2) out += static_cast<char>(strtol(std::string(s, 2).c_str(), nullptr, 16)); return out; }
static std::string Hex(const std::string& s) { std::string out; char b[4]; for (unsigned char c : s) { snprintf(b, sizeof(b), "%02x", c); out += b; } return out; }
int main() {
    static char line[1 << 20];
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\\n")] = 0;
        const std::string s = line + 2;
        std::string r;
        uint8_t t[7];
        switch (line[0]) {
            case 'H': r = std::to_string(MediaPlayer::Hash(s)); break;
            case 'T': r = Content::Title(s); break;
            case 'D': r = SixDigits(s.c_str()); break;
            case 'U': r = Hex(Transfer::Decode(s)); break;
            case 'A': r = Transfer::Allowed(Bytes(s.c_str())) ? "1" : "0"; break;
            case 'Q': r = Transfer::Quote(Bytes(s.c_str())); break;
            case 'S': r = std::to_string(Sensors::ToSeconds(reinterpret_cast<const uint8_t*>(Bytes(s.c_str()).data()))); break;
            case 'F': Sensors::FromSeconds(atoll(s.c_str()), t); r = Hex(std::string(reinterpret_cast<char*>(t), 7)); break;
            case 'P': { int g = 0, mv = 0; sscanf(s.c_str(), "%d %d", &g, &mv); r = std::to_string(Sensors::Percent(g, mv)); break; }
            case 'C': {      // 一张 24×24 的图
                uint16_t p[576];
                Dither(reinterpret_cast<const uint8_t*>(Bytes(s.c_str()).data()), p, 24);
                for (int c : p) r += std::to_string(c) + ' ';
                break;
            }
            case 'W': {      // 一秒一个字母：l 安静，v 有人说话，u 听懂一句，t 在想，s 它在说。前面加 ! 表示别等太久。答案是第几秒挂断
                ChatWatch w;
                const bool hurry = s[0] == '!';
                int at = 0;
                for (size_t i = hurry; i < s.size() && !at; i++) if (w.GiveUp(s[i] == 'u' || s[i] == 's', s[i] == 'v', hurry && s[i] != 't')) at = w.seconds;
                r = std::to_string(at);
                break;
            }
            case 'V': { Adpcm d; for (unsigned char c : Bytes(s.c_str())) r += std::to_string(d.Decode(c & 15)) + ' ', r += std::to_string(d.Decode(c >> 4)) + ' '; break; }
        }
        printf("%s\\n", r.c_str());
    }
}
'''
out = ROOT / 'build/hosttest'
out.mkdir(parents=True, exist_ok=True)
(out / 'a.cc').write_text(code, 'utf-8')
zig, cache = ROOT / '.deps/zig/ziglang/zig.exe', str(ROOT / '.deps/zig-cache')
subprocess.run([str(zig), 'c++', '-std=c++20', '-O1', '-Wall', str(out / 'a.cc'), '-o', str(out / 'a.exe')], check=True, env={**os.environ, 'ZIG_GLOBAL_CACHE_DIR': cache, 'ZIG_LOCAL_CACHE_DIR': cache})


def same(want):
    return lambda got: got == str(want)


cases = []      # (代号, 参数, 核对的办法, 应为什么)
def add(kind, arg, want, check=None):
    cases.append((kind, arg, check or same(want), want))


for p in voice.phrases():
    add('H', p, voice.fnv1a(p))
for name in ('01 小兔子的月亮灯', '海边', '3', '12-34 海边', '2024 夏天', '...', '3只小熊', '03小青蛙', '2、小猪', '007', '10. A.B'):
    add('T', f'/sdcard/stories/{name}.mp3', sdcard.title(name))
for text, want in (('请登录控制台，输入验证码 580316', '580316'), ('1234567 不是', ''), ('580316', '580316'), ('没有数字', ''), ('12345 然后 654321。', '654321')):
    add('D', text, want)

# 传内容：网址解码、哪些文件许碰、JSON 引号
for text in ('stories/01 小兔子.mp3', 'a+b c%', '100%', ''):
    add('U', quote(text, safe=''), text.encode().hex())
    add('U', quote(text, safe='').replace('%20', '+'), text.encode().hex())
for text, want in {'stories/01 小兔子.mp3': 1, 'stories/a.wav': 1, 'stories/a.jpg': 1, 'photos/a.jpg': 1, 'stories/3只小熊.MP3': 1, 'photos/a.JPEG': 1, 'stories/a.jpeg': 0, 'photos/a.mp3': 0, 'stories/.part': 0, 'stories/.mp3': 0, 'stories/ a.mp3': 0, 'stories/a': 0, 'stories/a.txt': 0,
                   'a.mp3': 0, '/stories/a.mp3': 0, 'stories/../a.mp3': 0, 'stories/b/a.mp3': 0, 'stories/a\\b.mp3': 0, 'stories/a\nb.mp3': 0, 'guoguo/say/a.mp3': 0, 'stories/': 0, '': 0, 'stories/' + '长' * 70 + '.mp3': 0, 'stories/a?.mp3': 0}.items():
    add('A', text.encode().hex(), want)
for text in ('小"兔\\子', '普通'):
    add('Q', text.encode().hex(), '"' + text.replace('\\', '\\\\').replace('"', '\\"') + '"')

# 时钟芯片：和 Python 的日历对照，来回换算
utc = datetime.timezone.utc
bcd = lambda n: n // 10 << 4 | n % 10
for d in [datetime.datetime(y, m, day, 23, 59, 58, tzinfo=utc) for y in (2000, 2025, 2028, 2099) for m, day in ((1, 1), (2, 28), (3, 1), (12, 31))] + [datetime.datetime(2028, 2, 29, 0, 0, 0, tzinfo=utc)]:
    regs = bytes(map(bcd, (d.second, d.minute, d.hour, d.day, d.isoweekday() % 7, d.month, d.year - 2000)))
    add('S', regs.hex(), int(d.timestamp()))
    add('F', str(int(d.timestamp())), regs.hex())
add('S', '80000001010125', -1)      # 停过电
add('S', '00000001011325', -1)      # 没有 13 月

# 聊完了自己挂断：对答不断就一直聊；旁边说个不停、但没有一句是对它说的，也要挂断
chat = 'vvutsssll'
for text, want in ((chat * 60, 0), ('!' + chat * 60, 0), ('s' * 200, 0), ('l' * 99, 30), ('v' * 99, 30), ('!' + 'l' * 99, 10), ('!' + 'v' * 99, 30), ('!' + 'v' * 13 + 'l' * 9, 15), ('!' + chat + 'l' * 99, 17), ('u' + 't' * 99, 31), ('!u' + 't' * 99, 31)):
    add('W', text, want)

# 电量：量得准就用电量计的，差太多就按电压估；电压越高电越多
add('P', '56 3820', 56)
add('P', '0 4200', 100)
add('P', '100 3300', 0)
add('P', '-1 3800', 50)
for mv in range(3200, 4250, 10):
    add('P', f'-1 {mv}', '0~100', lambda g: 0 <= int(g) <= 100)

# 声音：压缩再解开，和原来的差别要小
wave = array.array('h', (int(12000 * math.sin(i * i / 9000) * math.sin(i / 400)) for i in range(8000)))
packed = voice.encode(wave)
def close(got):
    back = list(map(int, got.split()))
    noise = sum((a - b) ** 2 for a, b in zip(wave, back)) / len(wave)
    return len(back) == len(wave) and 10 * math.log10(sum(a * a for a in wave) / len(wave) / noise) > 18
add('V', packed.hex(), '信噪比大于 18 dB', close)

# 照片的颜色：和插画用的办法一致，纯黑、纯白不变，平均颜色也不变
pattern = [int(n) for n in re.search(r'const B = \[(.*?)\]', (ROOT / 'tools/art.mjs').read_text('utf-8'), re.S)[1].split(',')]
noise = random.Random(1)
def dithered(px):
    q = lambda v, top, i: min(top, math.floor(v * top / 255 + (pattern[i // 24 % 8 * 8 + i % 24 % 8] + 0.5) / 64))
    return ''.join(f'{q(r, 31, i) << 11 | q(g, 63, i) << 5 | q(b, 31, i)} ' for i, (r, g, b) in enumerate(px))
for px in ([(0, 0, 0)] * 576, [(255, 255, 255)] * 576, [(i % 24 * 11, i // 24 * 11, 255 - i % 24 * 11) for i in range(576)], [tuple(noise.randrange(256) for _ in range(3)) for _ in range(576)]):
    add('C', bytes(v for p in px for v in p).hex(), dithered(px))
def smooth(got):
    p = list(map(int, got.split()))
    return all(abs(sum(p_ >> shift & top for p_ in p) / len(p) * 255 / top - v) < 0.7 for shift, top, v in ((11, 31, 200), (5, 63, 101), (0, 31, 77)))
add('C', bytes((200, 101, 77)).hex() * 576, '平均颜色还是 200, 101, 77', smooth)

r = subprocess.run([str(out / 'a.exe')], input='\n'.join(f'{k} {t}' for k, t, _, _ in cases).encode(), capture_output=True, check=True)
got = r.stdout.decode('utf-8').splitlines()
bad = [(k, t, w, g) for (k, t, check, w), g in zip(cases, got) if not check(g)]
for k, t, w, g in bad:
    print(f'失败  {k} {t[:60]!r}: 应为 {str(w)[:80]!r}，固件算出 {g[:80]!r}')
rising = [int(g) for (_, _, _, w), g in zip(cases, got) if w == '0~100']
if rising != sorted(rising):
    bad.append('电量')
    print('失败  电压升高时，估出来的电量反而变少了')

# 语音包的格式，照 media_player.cc 的读法读一遍
pack = (ROOT / 'build/voice.bin').read_bytes()
table = {h: (at, size) for h, at, size in struct.iter_unpack('<III', pack[8:8 + 12 * struct.unpack_from('<I', pack, 4)[0]])}
missing = [p for p in voice.phrases() if voice.fnv1a(p) not in table]
broken = pack[:4] != b'SND1' or any(at + size > len(pack) for at, size in table.values())
magic = re.search(r'MapPartition\("voice", "(\w+)"\)', (BOARD / 'media_player.cc').read_text('utf-8'))[1]
print(f'{len(cases) - len(bad)}/{len(cases)} 项一致；语音包 {len(table)} 句，缺 {len(missing)} 句 {missing[:5]}{"，格式不对" if broken or magic != "SND1" else ""}')
sys.exit(1 if bad or missing or broken or magic != 'SND1' or len(got) != len(cases) else 0)
