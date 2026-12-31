"""把固件里不碰硬件的函数原样取出，在电脑上编译运行，和 Python 算的对照。python tools/hosttest.py"""
import array
import datetime
import math
import random
import re
import struct
import subprocess
import sys
from pathlib import Path
from urllib.parse import quote

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import sdcard  # noqa: E402
import voice  # noqa: E402

BOARD = ROOT / 'firmware/board'


def func(file, start):
    """按大括号配对取出一个函数、结构体或表格"""
    s = (ROOT / file if '/' in file else BOARD / file).read_text('utf-8')
    i = s.index(start)
    depth, j = 0, s.index('{', i)
    while True:
        depth += {'{': 1, '}': -1}.get(s[j], 0)
        j += 1
        if depth == 0:
            return s[i:j] + (';' if start.startswith('struct') or '[' in start else '') + '\n'


# 每行一个用例：函数的代号，空格，参数。字节用十六进制写
code = '''#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <iterator>
#include <string>
#include <utility>
#include <vector>
#include "louder.h"
struct Content {
    static std::string Title(const std::string&);
    struct Size { uint16_t w, h; };
''' + re.search(r'    static constexpr int kLongest.*', (BOARD / 'content.h').read_text('utf-8'))[0] + '''
    static int32_t Front(int fd, int32_t size, Size* dots);
};
static std::string tail_;      // 假的文件，只有最后几个字节
static long pread(int, void* to, size_t n, long at) { return at < 0 || n != tail_.size() ? -1 : (memcpy(to, tail_.data(), n), static_cast<long>(n)); }
struct MediaPlayer { static uint32_t Hash(const std::string&); };
struct Transfer { static std::string Decode(const std::string&); static bool Allowed(const std::string&); static std::string Quote(const std::string&); };
struct Sensors { static int64_t ToSeconds(const uint8_t bcd[7]); static void FromSeconds(int64_t utc, uint8_t bcd[7]); static int Percent(int gauge, int millivolts); };
''' + ''.join(func(*f) for f in (
    ('media_player.cc', 'struct Adpcm'), ('media_player.cc', 'uint32_t MediaPlayer::Hash'), ('content.cc', 'std::string Content::Title'), ('content.cc', 'int32_t Content::Front'), ('ui/photo.c', 'static const uint8_t PATTERN['), ('ui/photo.c', 'void kids_ui_dither'), ('guoguo_display.cc', 'static std::string SixDigits'), ('guoguo_display.h', 'struct ChatWatch'), ('nap.h', 'struct Nap'), ('nap.h', 'struct Lift'), ('guoguo_codec.h', 'struct Loudness'),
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
            case 'C': {      // 一张 24×24 的图，和板子一样分几次：8 行、16 行
                uint16_t p[576];
                const std::string rgb = Bytes(s.c_str());
                for (int y = 0, n = 8; y < 24; y += n, n = 16) kids_ui_dither(reinterpret_cast<const uint8_t*>(rgb.data()) + y * 72, p + y * 24, 24, n, y);
                for (int c : p) r += std::to_string(c) + ' ';
                break;
            }
            case 'R': {      // 文件多大，最后 8 个字节
                Content::Size dots = {};
                tail_ = Bytes(s.c_str() + s.find(' ') + 1);
                const int front = Content::Front(0, atoi(s.c_str()), &dots);
                r = std::to_string(front) + ' ' + std::to_string(dots.w) + ' ' + std::to_string(dots.h);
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
            case 'N': {      // 是晃醒的吗，动之前躺了多久，几次没人玩；几时几分，哪一天；哪天玩够了
                Nap nap;
                tm t = {};
                int shaken = 0, still = 0;
                sscanf(s.c_str(), "%d %d %d %d:%d %d %d %d", &shaken, &still, &nap.ignored, &t.tm_hour, &t.tm_min, &t.tm_year, &t.tm_yday, &nap.full_day);
                nap.bedtime = 20 * 60 + 30;
                r = std::to_string(nap.After(shaken, still, t));
                break;
            }
            case 'M': {      // 开机后第几毫秒动了一次。答案是第几毫秒算被拿起来
                Lift lift;
                char* p = line + 1;
                while (*p == ' ') { const int64_t now = strtoll(p, &p, 10); if (lift.Moved(now)) r += std::to_string(now) + ' '; }
                break;
            }
            case 'B': {      // 多响×多少个 10 毫秒。答案是最后有多响
                Loudness l;
                int peak = 0, times = 0, used = 0;
                for (const char* p = s.c_str(); sscanf(p, "%dx%d%n", &peak, &times, &used) == 2; p += used) while (times--) l.Add(peak);
                r = std::to_string(l.Recent());
                break;
            }
            case 'V': {      // 和 Track::NextOfClip 一样，5 个字节是 8 个采样
                Adpcm d;
                const std::string b = Bytes(s.c_str());
                for (size_t at = 0; at + 5 <= b.size(); at += 5) {
                    uint64_t bits = 0;
                    memcpy(&bits, b.data() + at, 5);
                    for (int i = 0; i < 8; i++, bits >>= 5) r += std::to_string(d.Decode(bits & 31)) + ' ';
                }
                break;
            }
            case 'L': {      // 每次送多少个采样，然后是几段声音：多响:采样
                Louder l;
                std::vector<int16_t> all, part;
                char* p = line + 2;
                const size_t step = strtoul(p, &p, 10);
                while (*p == ' ') {
                    int level = strtol(p + 1, &p, 10);
                    char* end = strchr(++p, ' ');
                    if (!end) end = p + strlen(p);
                    const std::string b = Bytes(std::string(p, end).c_str());
                    p = end;
                    const auto* x = reinterpret_cast<const int16_t*>(b.data());
                    for (size_t i = 0, n = b.size() / 2; i < n; i += step, level = Louder::kContinue) {
                        part.assign(x + i, x + std::min(i + step, n));
                        l.Process(part, level);
                        all.insert(all.end(), part.begin(), part.end());
                    }
                }
                part.clear();
                l.Finish(part);
                all.insert(all.end(), part.begin(), part.end());
                for (int v : all) r += std::to_string(v) + ' ';
                break;
            }
        }
        printf("%s\\n", r.c_str());
    }
}
'''
out = ROOT / 'build/hosttest'
out.mkdir(parents=True, exist_ok=True)
(out / 'a.cc').write_text(code, 'utf-8')
voice.compile_c(out / 'a.cc', out / 'a.exe', '-std=c++20', '-I', str(BOARD))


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

# 断电睡觉时拿起来要不要醒。晚安时间是 20:30，今天是 2026 年第 200 天
WAKE, LISTEN, WAIT, WAIT_LONG = range(4)
today = 126 * 366 + 200
for shaken, still, ignored, clock, day, full, want in (
        (1, 30, 0, '15:00', 200, -1, WAKE), (1, 86400, 4, '6:00', 200, -1, WAKE), (1, 29, 0, '15:00', 200, -1, WAIT), (1, 0, 0, '15:00', 200, -1, WAIT),      # 躺了一会儿才算拿起来
        (0, -1, 0, '15:00', 200, -1, LISTEN), (0, 0, 0, '15:00', 200, -1, WAIT), (0, 50, 0, '15:00', 200, -1, WAIT),      # 自己醒来看：没动过，才又等着被拿起来
        (1, 999, 0, '20:29', 200, -1, WAKE), (1, 999, 0, '20:30', 200, -1, WAIT_LONG), (1, 999, 0, '0:00', 200, -1, WAIT_LONG), (1, 999, 0, '5:59', 200, -1, WAIT_LONG), (0, -1, 0, '23:00', 200, -1, WAIT_LONG),      # 夜里不醒
        (1, 999, 0, '15:00', 200, today, WAIT_LONG), (0, -1, 0, '15:00', 200, today, WAIT_LONG), (1, 999, 0, '9:00', 201, today, WAKE), (1, 999, 0, '9:00', 0, 126 * 366 + 364, WAKE),      # 今天玩够了，明天再醒
        (0, -1, 5, '15:00', 200, -1, LISTEN), (0, 3, 5, '15:00', 200, -1, WAIT_LONG), (1, 3, 5, '15:00', 200, -1, WAIT_LONG), (1, 999, 5, '15:00', 200, -1, WAKE),      # 在车上：老是没人玩，就隔久一点再看
        (1, -1, 0, '15:00', 200, -1, WAIT)):      # 六轴没回应，不能醒个不停
    add('N', f'{shaken} {still} {ignored} {clock} 126 {day} {full}', want)
add('N', '1 999 0 0:05 70 0 -1', WAKE)      # 时钟没走，不知道几点

# 醒着时算不算被拿起来：磕一下桌子只动一两下；拿起来会接着动。放下 30 秒以后，再拿起来又算一次
def moves(*bursts):
    return ' '.join(str(int(start * 1000 + i * 91)) for start, n in bursts for i in range(n))
for bursts, want in ((((100, 1),), ''), (((100, 3),), ''), (((100, 4),), '100273 '), (((100, 20),), '100273 '), (((100, 2), (103, 2), (106, 2), (109, 3)), ''), (((100, 2), (103, 12)), '103273 '),
                     (((100, 12), (110, 12), (130, 12)), '100273 '), (((100, 12), (130.7, 12)), '100273 '), (((100, 12), (132, 12)), '100273 132273 '), (((100, 12), (115, 1), (132, 12)), '100273 132273 ')):
    add('M', moves(*bursts), want)

# 喊它的声音有多响：看刚才 1.5 秒里响了好一会儿的，磕一下桌子不算
for text, want in (('0x0', 0), ('80x150', 80), ('80x140 20000x3 80x7', 80), ('80x60 900x20 300x70', 900), ('2000x50 80x150', 80), ('80x100 500x9 80x20', 80), ('80x100 500x10 80x20', 500), ('32768x150', 32768)):
    add('B', text, want)

# 电量：量得准就用电量计的，差太多就按电压估；电压越高电越多
add('P', '56 3820', 56)
add('P', '0 4200', 100)
add('P', '100 3300', 0)
add('P', '-1 3800', 50)
for mv in range(3200, 4250, 10):
    add('P', f'-1 {mv}', '0~100', lambda g: 0 <= int(g) <= 100)

# 录音：压缩再解开，和原来的差别要小
wave = array.array('h', (int(12000 * math.sin(i * i / 9000) * math.sin(i / 400)) for i in range(8000)))
voice.encode([(wave, out / 'wave.adpcm')])
packed = (out / 'wave.adpcm').read_bytes()
def close(got):
    back = list(map(int, got.split()))
    noise = sum((a - b) ** 2 for a, b in zip(wave, back)) / len(wave)
    return len(back) == len(wave) and 10 * math.log10(sum(a * a for a in wave) / len(wave) / noise) > 25
add('V', packed[2:].hex(), '信噪比大于 25 dB', close)

# 送到喇叭之前的处理。loud 是有效值，tone 是一段单音
TARGET, CEILING = (int(re.search(rf'{k} = (\d+)', (BOARD / 'louder.h').read_text('utf-8'))[1]) for k in ('kTarget', 'kCeiling'))
loud = lambda x: math.sqrt(sum(v * v for v in x) / len(x))
tone = lambda size, seconds, hz=1000: [int(size * math.sin(2 * math.pi * hz * i / 24000)) for i in range(int(24000 * seconds))]
def play(check, *parts, step=1536):
    n = sum(len(x) for _, x in parts)
    text = ' '.join(f'{level}:{array.array("h", x).tobytes().hex()}' for level, x in parts)
    add('L', f'{step} {text}', check.__doc__, lambda got: (lambda y: len(y) == n and check(y))(list(map(int, got.split()))))
jump = lambda x: max(abs(a - b) for a, b in zip(x, x[1:]))
def about(level, x):
    return abs(20 * math.log10(loud(x) / level)) < 1
def known(y):
    """知道多响：从头到尾都调到一样响"""
    return about(TARGET, y[2400:-2400])
def learned(y):
    """不知道多响：半秒以后就调好了"""
    return about(TARGET, y[12000:-2400])
def most(y):
    """特别轻的，最多放大到五倍"""
    return about(5 * 200 / math.sqrt(2), y[2400:-2400])
def flat(y):
    """再响也不削顶"""
    return CEILING * 0.9 < max(map(abs, y)) <= CEILING
def smooth_stop(y):
    """停在半路上、换成另一段，都不会“啪”一声"""
    return jump(y) < 1.1 * jump(y[2400:9600]) and abs(y[-1]) < 200 and abs(y[0]) < 200
def no_hum(y):
    """小喇叭发不出的 50 Hz 去掉九成"""
    return loud(y[2400:-2400]) < 0.1 * TARGET
def same_pieces(y):
    """一次送多少都一样"""
    whole.append(y)
    return y == whole[0]
whole = []
for size in (2000, 5000, 9000):
    play(known, (int(size / math.sqrt(2)), tone(size, 1)))
    play(learned, (0, tone(size, 2)))
play(most, (100, tone(200, 1)))
bang = [32767 if i // 240 % 9 == 0 and i // 12 % 2 else -32768 if i // 240 % 9 == 0 else v // 8 for i, v in enumerate(tone(9000, 1))]
play(flat, (1000, bang))
play(flat, (0, bang))
play(smooth_stop, (7071, tone(10000, 0.5)[:12006]), (7071, [-v for v in tone(10000, 0.5)][6:12006]))      # 都断在最高点上
play(no_hum, (TARGET, tone(9000, 1, 50)))
for step in (1536, 1440, 377, 5000, 50):
    play(same_pieces, (0, bang[:9000]), (3000, tone(4000, 0.3, 700)), step=step)

# 照片的颜色：和插画、电脑工具用的办法一致，纯黑、纯白不变，平均颜色也不变
pattern = [int(n) for n in re.search(r'const B = \[(.*?)\]', (ROOT / 'tools/art.mjs').read_text('utf-8'), re.S)[1].split(',')]
noise = random.Random(1)
def dithered(px):
    q = lambda v, top, i: min(top, math.floor(v * top / 255 + (pattern[i // 24 % 8 * 8 + i % 24 % 8] + 0.5) / 64))
    return ''.join(f'{q(r, 31, i) << 11 | q(g, 63, i) << 5 | q(b, 31, i)} ' for i, (r, g, b) in enumerate(px))
for px in ([(0, 0, 0)] * 576, [(255, 255, 255)] * 576, [(i % 24 * 11, i // 24 * 11, 255 - i % 24 * 11) for i in range(576)], [tuple(noise.randrange(256) for _ in range(3)) for _ in range(576)]):
    im = Image.new('RGB', (24, 24))
    im.putdata(px)
    assert dithered(px) == ''.join(f'{c} ' for c, in struct.iter_unpack('<H', sdcard.screen(im))), '电脑工具换的颜色不对'
    add('C', bytes(v for p in px for v in p).hex(), dithered(px))
def smooth(got):
    p = list(map(int, got.split()))
    return all(abs(sum(p_ >> shift & top for p_ in p) / len(p) * 255 / top - v) < 0.7 for shift, top, v in ((11, 31, 200), (5, 63, 101), (0, 31, 77)))
add('C', bytes((200, 101, 77)).hex() * 576, '平均颜色还是 200, 101, 77', smooth)

# 照片文件分成两段：前面的 JPEG 有多长，后面给玩具看的点有多大。写坏了的，就当整个文件是一张 JPEG
for size, w, h, tag, front in ((50000 + 480 * 360 * 2 + 8, 480, 360, b'R565', 50000), (9 + 1080 * 360 * 2, 1080, 360, b'R565', 1), (9 + 2, 1, 1, b'R565', 1),
                               (50000, 480, 360, b'YCC3', 0), (50000, 480, 360, b'R565', 0), (8 + 480 * 360 * 2, 480, 360, b'R565', 0), (50000, 0, 360, b'R565', 0), (50000, 360, 0, b'R565', 0),
                               (9 + 1088 * 8 * 2, 1088, 8, b'R565', 0), (9 + 1080 * 368 * 2, 1080, 368, b'R565', 0), (50000, 65535, 65535, b'R565', 0), (8, 480, 360, b'R565', 0), (3, 480, 360, b'R565', 0)):
    add('R', f'{size} {(struct.pack("<HH", w, h) + tag).hex()}', f'{front} {w} {h}' if front else f'{size} 0 0')
saved = out / 'a.jpg'
sdcard.save(im, saved)
data = saved.read_bytes()
add('R', f'{len(data)} {data[-8:].hex()}', f'{len(data) - 8 - 24 * 24 * 2} 24 24')
assert Image.open(saved).size == (24, 24), '别的软件要看得到前面那张'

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
broken = pack[:4] != b'SND2' or any(at + size > len(pack) for at, size in table.values())
magic = re.search(r'MapPartition\("voice", "(\w+)"\)', (BOARD / 'media_player.cc').read_text('utf-8'))[1]
print(f'{len(cases) - len(bad)}/{len(cases)} 项一致；语音包 {len(table)} 句，缺 {len(missing)} 句 {missing[:5]}{"，格式不对" if broken or magic != "SND2" else ""}')
sys.exit(1 if bad or missing or broken or magic != 'SND2' or len(got) != len(cases) else 0)
