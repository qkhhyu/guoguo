"""把一个文件夹里的故事和照片整理成存储卡的格式：python tools/sdcard.py 素材文件夹 [-o 输出文件夹]

内容多的时候用它比在手机网页上一个个传快。素材文件夹里放 stories/（mp3 或 wav，可配同名图片做封面）和 photos/（普通照片）。
输出默认是 build/sdcard/，把里面的东西复制到 FAT32 格式的存储卡根目录即可。玩具自带的故事和声音在固件里，不用放。
会顺便给每个故事合成一句名字，孩子翻到它时念出来；没有的话，玩具会放几秒开头。
"""
import argparse
import re
import shutil
from pathlib import Path

from PIL import Image, ImageDraw, ImageOps

from voice import ROOT, fnv1a, speak

IMAGES = {'.jpg', '.jpeg', '.png', '.webp', '.bmp'}


def title(name):
    """和 firmware/board/content.cc 的 Title 一致：去掉开头的序号，“3只小熊” 不动"""
    m = re.fullmatch(r'([0-9]+)(?![0-9])([ ._、-]*)(?![ ._、-])(.+)', name)
    return m[3] if m and (m[2] or m[1][0] == '0') else name


def round_jpeg(src, dst):
    im = ImageOps.exif_transpose(Image.open(src)).convert('RGB')
    im = ImageOps.fit(im, (360, 360), Image.LANCZOS, centering=(0.5, 0.42))      # 人脸通常偏上
    mask = Image.new('L', (720, 720), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, 719, 719), fill=255)
    out = Image.new('RGB', (360, 360))
    out.paste(im, mask=mask.resize((360, 360), Image.LANCZOS))
    out.save(dst, 'JPEG', quality=86, subsampling='4:2:0', progressive=False)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('source', type=Path)
    ap.add_argument('-o', '--out', type=Path, default=ROOT / 'build/sdcard')
    a = ap.parse_args()
    stories, photos, say = a.out / 'stories', a.out / 'photos', a.out / 'guoguo/say'
    for d in (stories, photos, say):
        d.mkdir(parents=True, exist_ok=True)
    names = []
    for f in sorted((a.source / 'stories').glob('*')):
        if f.suffix.lower() in ('.mp3', '.wav'):
            shutil.copy2(f, stories / (f.stem + f.suffix.lower()))
            names.append(title(f.stem))
            cover = next((c for c in f.parent.glob(f'{glob_safe(f.stem)}.*') if c.suffix.lower() in IMAGES), None)
            if cover:
                round_jpeg(cover, stories / f'{f.stem}.jpg')
    for f in sorted((a.source / 'photos').glob('*')):
        if f.suffix.lower() in IMAGES:
            round_jpeg(f, photos / f'{f.stem}.jpg')
    speak([(t, say / f'{fnv1a(t):08x}.wav') for t in dict.fromkeys(names) if not (say / f'{fnv1a(t):08x}.mp3').exists()], 24000)
    size = sum(f.stat().st_size for f in a.out.rglob('*') if f.is_file())
    print(f'{len(names)} 个故事，{len(list(photos.glob("*.jpg")))} 张照片，共 {size / 1048576:.1f} MB -> {a.out}')


def glob_safe(s):
    return re.sub(r'([\[\]*?])', r'[\1]', s)


if __name__ == '__main__':
    main()
