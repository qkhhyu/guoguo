"""把一个文件夹里的故事和照片整理成存储卡的格式：python tools/sdcard.py 素材文件夹 [-o 输出文件夹]

内容多的时候用它比在手机网页上一个个传快。素材文件夹里放 stories/（mp3 或 wav，可配同名图片做封面）和 photos/（普通照片）。
输出默认是 build/sdcard/，把里面的东西复制到 FAT32 格式的存储卡根目录即可。玩具自带的故事和声音在固件里，不用放。
会顺便给每个故事合成一句名字，孩子翻到它时念出来；没有的话，玩具会放几秒开头。
"""
import argparse
import io
import re
import shutil
import struct
import sys
from pathlib import Path

from PIL import Image, ImageCms, ImageDraw, ImageFilter, ImageOps

from voice import ROOT, fnv1a, speak

Image.MAX_IMAGE_PIXELS = None      # 都是自己家的照片，两亿像素的也收
IMAGES = {'.jpg', '.jpeg', '.png', '.webp', '.bmp'}
GRAIN = [int(n) for n in re.search(r'const B = \[(.*?)\]', (ROOT / 'tools/art.mjs').read_text('utf-8'), re.S)[1].split(',')]


def title(name):
    """和 firmware/board/content.cc 的 Title 一致：去掉开头的序号，“3只小熊” 不动"""
    m = re.fullmatch(r'([0-9]+)(?![0-9])([ ._、-]*)(?![ ._、-])(.+)', name)
    return m[3] if m and (m[2] or m[1][0] == '0') else name


# 下面三个和传内容的网页 firmware/web/transfer.html 做法一样，放进去的照片用哪种办法都一样清楚
def shrink(src, longest):
    """整张缩小，不裁剪：短边 360，长宽都凑成 8 的倍数，再锐化一点点"""
    im = Image.open(src)
    im.draft('RGB', (1440, 1440))      # 手机拍的大照片，打开时先缩小一些，又快又省内存
    im = ImageOps.exif_transpose(im)
    if im.mode in ('RGB', 'RGBA') and im.info.get('icc_profile'):      # 苹果手机的照片用的是另一套颜色，不换过来会发灰
        im = ImageCms.profileToProfile(im, ImageCms.ImageCmsProfile(io.BytesIO(im.info['icc_profile'])), ImageCms.createProfile('sRGB'))
    im = im.convert('RGBA')
    im = Image.alpha_composite(Image.new('RGBA', im.size, 'white'), im).convert('RGB')
    k = min(360 / min(im.size), longest / max(im.size))
    im = im.resize([max(8, int(v * k / 8 + .5) * 8) for v in im.size], Image.LANCZOS)
    return im.filter(ImageFilter.Kernel((3, 3), [a * b for a in (-.07, 1.14, -.07) for b in (-.07, 1.14, -.07)], 1))


def screen(im):
    """每一个点换成玩具屏幕的颜色，一个点两个字节，和 ui/photo.c 的 kids_ui_dither 一样"""
    out, w, px = bytearray(), im.width, im.tobytes()
    for i, (r, g, b) in enumerate(zip(px[::3], px[1::3], px[2::3])):
        extra = (GRAIN[i // w % 8 * 8 + i % w % 8] * 2 + 1) * 255
        out += ((r * 3968 + extra) // 32640 << 11 | (g * 8064 + extra) // 32640 << 5 | (b * 3968 + extra) // 32640).to_bytes(2, 'little')
    return bytes(out)


def save(im, dst):
    """前面是一张普通的 JPEG，后面接着给玩具看的点。为什么要这样，见 firmware/board/content.h"""
    out = io.BytesIO()
    im.save(out, 'JPEG', quality=85)
    dst.write_bytes(out.getvalue() + screen(im) + struct.pack('<HH', *im.size) + b'R565')


def whole_photo(src, dst):
    save(shrink(src, 1080), dst)      # 特别长的全景照片，玩具的内存放不下，再缩小一点


def round_cover(src, dst):
    im = shrink(src, 1e9)
    left, top = (im.width - 360) // 2, int((im.height - 360) * .42 + .5)      # 人脸通常偏上
    mask = Image.new('L', (720, 720), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, 719, 719), fill=255)
    out = Image.new('RGB', (360, 360))
    out.paste(im.crop((left, top, left + 360, top + 360)), mask=mask.resize((360, 360), Image.LANCZOS))
    save(out, dst)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('source', type=Path)
    ap.add_argument('-o', '--out', type=Path, default=ROOT / 'build/sdcard')
    a = ap.parse_args()
    stories, photos, say = a.out / 'stories', a.out / 'photos', a.out / 'guoguo/say'
    for d in (stories, photos, say):
        d.mkdir(parents=True, exist_ok=True)
    names, broken = [], []

    def picture(make, src, *more):
        try:
            make(src, *more)
        except Exception as e:      # 坏了一张，别的照样放
            broken.append(f'{src.name}（{e}）')

    for f in sorted((a.source / 'stories').glob('*')):
        if f.suffix.lower() in ('.mp3', '.wav'):
            shutil.copy2(f, stories / (f.stem + f.suffix.lower()))
            names.append(title(f.stem))
            cover = next((c for c in f.parent.glob(f'{glob_safe(f.stem)}.*') if c.suffix.lower() in IMAGES), None)
            if cover:
                picture(round_cover, cover, stories / f'{f.stem}.jpg')
    for f in sorted((a.source / 'photos').glob('*')):
        if f.suffix.lower() in IMAGES:
            picture(whole_photo, f, photos / f'{f.stem}.jpg')
    speak([(t, say / f'{fnv1a(t):08x}.wav') for t in dict.fromkeys(names) if not (say / f'{fnv1a(t):08x}.mp3').exists()], 24000)
    size = sum(f.stat().st_size for f in a.out.rglob('*') if f.is_file())
    print(f'{len(names)} 个故事，{len(list(photos.glob("*.jpg")))} 张照片，共 {size / 1048576:.1f} MB -> {a.out}')
    if broken:
        sys.exit('这些图打不开，没有放进去：\n  ' + '\n  '.join(broken))


def glob_safe(s):
    return re.sub(r'([\[\]*?])', r'[\1]', s)


if __name__ == '__main__':
    main()
