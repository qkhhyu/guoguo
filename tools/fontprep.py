# 从可变字体里取出用到的字，固定成一个粗细。由 tools/fonts.mjs 调用。
import sys
from fontTools.subset import Subsetter, Options
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

src, dst, weight, chars = sys.argv[1], sys.argv[2], float(sys.argv[3]), open(sys.argv[4], encoding='utf-8').read()
font = TTFont(src)
opt = Options()
opt.layout_features = []
opt.notdef_outline = True
sub = Subsetter(opt)
sub.populate(text=chars)
sub.subset(font)
instantiateVariableFont(font, {'wght': weight}, inplace=True)
font.save(dst)
