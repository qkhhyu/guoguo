"""整理 SD 卡内容：python tools/sdcard.py [素材文件夹] [-o 输出文件夹] [--sample]

素材文件夹里放 stories/（mp3 或 wav，可配同名图片做封面）和 photos/（普通照片）。
输出默认是 build/sdcard/，把里面的东西复制到 FAT32 格式的 SD 卡根目录即可。
--sample 会加上三个示例故事和三张示例照片，方便第一次上板。

界面短句用 Windows 自带的中文语音合成，只适合自己试用；正式版请换成真人录音（文件名不变）。
"""
import argparse
import itertools
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageOps

ROOT = Path(__file__).resolve().parent.parent
IMAGES = {'.jpg', '.jpeg', '.png', '.webp', '.bmp'}


def fnv1a(text):
    """和 firmware/board/media_player.cc 的 PromptPath 一致"""
    h = 2166136261
    for b in text.encode('utf-8'):
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return f'{h:08x}'


def title(name):
    """和 firmware/board/content.cc 的 Title 一致：去掉开头的序号"""
    return re.sub(r'^[0-9 ._-]+', '', name) or name


def round_jpeg(src, dst):
    im = ImageOps.exif_transpose(Image.open(src)).convert('RGB')
    im = ImageOps.fit(im, (360, 360), Image.LANCZOS, centering=(0.5, 0.42))      # 人脸通常偏上
    mask = Image.new('L', (720, 720), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, 719, 719), fill=255)
    out = Image.new('RGB', (360, 360))
    out.paste(im, mask=mask.resize((360, 360), Image.LANCZOS))
    out.save(dst, 'JPEG', quality=86, subsampling='4:2:0', progressive=False)


def ui_phrases():
    """界面会念的全部句子，直接从 C 源码里收集"""
    colors = re.findall(r'"(\S+?)"', re.search(r'NAME\[\] = \{(.+?)\}', (ROOT / 'ui/app_game.c').read_text('utf-8')).group(1))
    out = []
    for f in ('theme.c', 'app_home.c', 'app_story.c', 'app_garden.c', 'app_game.c', 'app_media.c', 'core.c'):
        code = re.sub(r'/\*.*?\*/', '', (ROOT / 'ui' / f).read_text('utf-8'), flags=re.S)
        for s in re.findall(r'"((?:[^"\\]|\\.)*)"', code):
            if not re.search(r'[\u4e00-\u9fff]', s) or s in colors or re.fullmatch(r'小..', s):
                continue
            n = s.count('%s')
            out += [s.replace('%s', '{}').format(*c) for c in itertools.permutations(colors, n)] if n else [s]
    return list(dict.fromkeys(out))


def speak(jobs):
    """用 Windows 自带语音批量合成 24 kHz 单声道 WAV。jobs: [(文字, 文件)]"""
    jobs = [(t, str(p)) for t, p in jobs if not p.exists()]
    if not jobs:
        return
    if sys.platform != 'win32':
        print('不是 Windows，跳过语音合成')
        return
    todo = ROOT / 'build/speak.json'
    todo.parent.mkdir(exist_ok=True)
    todo.write_text(json.dumps([{'t': t, 'p': p} for t, p in jobs], ensure_ascii=False), 'utf-8-sig')
    ps = f'''
Add-Type -AssemblyName System.Speech
$s = New-Object System.Speech.Synthesis.SpeechSynthesizer
$v = $s.GetInstalledVoices() | Where-Object {{ $_.Enabled -and $_.VoiceInfo.Culture.Name -eq 'zh-CN' }} | Select-Object -First 1
if (-not $v) {{ Write-Output '没有安装中文语音'; exit 2 }}
$s.SelectVoice($v.VoiceInfo.Name); $s.Rate = -1
$f = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(24000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
foreach ($j in (Get-Content -Raw -Encoding UTF8 '{todo}' | ConvertFrom-Json)) {{ $s.SetOutputToWaveFile($j.p, $f); $s.Speak($j.t) }}
$s.SetOutputToNull(); Write-Output ('语音：' + $v.VoiceInfo.Name)'''
    r = subprocess.run(['powershell.exe', '-NoProfile', '-Command', ps], capture_output=True)
    print(r.stdout.decode('gbk', 'replace').strip() or r.stderr.decode('gbk', 'replace')[:400])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('source', nargs='?', type=Path)
    ap.add_argument('-o', '--out', type=Path, default=ROOT / 'build/sdcard')
    ap.add_argument('--sample', action='store_true')
    a = ap.parse_args()
    stories, photos, say = a.out / 'stories', a.out / 'photos', a.out / 'guoguo/say'
    for d in (stories, photos, say):
        d.mkdir(parents=True, exist_ok=True)
    names, jobs = [], []

    if a.source:
        for f in sorted((a.source / 'stories').glob('*')):
            if f.suffix.lower() in ('.mp3', '.wav'):
                shutil.copy2(f, stories / (f.stem + f.suffix.lower()))
                names.append(f.stem)
                cover = next((c for c in f.parent.glob(f'{glob_safe(f.stem)}.*') if c.suffix.lower() in IMAGES), None)
                if cover:
                    round_jpeg(cover, stories / f'{f.stem}.jpg')
        for f in sorted((a.source / 'photos').glob('*')):
            if f.suffix.lower() in IMAGES:
                round_jpeg(f, photos / f'{f.stem}.jpg')
                names.append(f.stem)
    if a.sample:
        code = (ROOT / 'sim/main.c').read_text('utf-8')
        rows = [re.findall(r'"([^"]+)"', r) for r in re.search(r'TITLES\[3\]\[3\] = \{(.+?)\n\};', code, re.S).group(1).strip().splitlines()]
        tales = re.findall(r'"([^"]+)"', re.search(r'TALES\[\] = \{(.+?)\n\};', code, re.S).group(1))
        for i, (name, tale) in enumerate(zip(rows[0], tales)):
            stem = f'{i + 1:02d} {name}'
            round_jpeg(ROOT / f'build/art/story_{i}.png', stories / f'{stem}.jpg')
            jobs.append((tale, stories / f'{stem}.wav'))
            names.append(stem)
        for i, name in enumerate(rows[1]):
            round_jpeg(ROOT / f'build/art/photo_{i}.png', photos / f'{i + 1:02d} {name}.jpg')
            names.append(f'{i + 1:02d} {name}')

    phrases = ui_phrases() + [title(n) for n in names]
    have = {p.stem for p in say.glob('*.mp3')}
    speak(jobs + [(t, say / f'{fnv1a(t)}.wav') for t in dict.fromkeys(phrases) if fnv1a(t) not in have])
    size = sum(f.stat().st_size for f in a.out.rglob('*') if f.is_file())
    print(f'{len(list(stories.glob("*.[mw][pa][3v]")))} 个故事，{len(list(photos.glob("*.jpg")))} 张照片，{len(set(phrases))} 句短句，共 {size / 1048576:.1f} MB -> {a.out}')


def glob_safe(s):
    return re.sub(r'([\[\]*?])', r'[\1]', s)


if __name__ == '__main__':
    main()
