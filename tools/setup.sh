#!/usr/bin/env bash
# 把开发依赖装到项目的 .deps/ 里，不改动系统环境。已有的会跳过。需要 node、python（带 fonttools）、git。
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .deps/fonts .deps/node
[ -d .deps/zig/ziglang ] || python -m pip install --quiet --no-deps --target .deps/zig ziglang==0.14.1
if [ ! -f .deps/lvgl/lvgl.h ]; then
  [ -d .deps/lvgl/.git ] || git clone -q --depth 1 --branch v9.5.0 --filter=blob:none --sparse https://github.com/lvgl/lvgl.git .deps/lvgl
  MSYS_NO_PATHCONV=1 git -C .deps/lvgl sparse-checkout set --no-cone '/src/' '/*.h' '/LICENCE.txt' '/COPYRIGHTS.md'
fi
[ -d .deps/node/node_modules/jsqr ] || (cd .deps/node && printf '{"name":"esp185-tools","private":true}\n' > package.json && npm install --silent --no-audit --no-fund @resvg/resvg-js@2.6.2 lv_font_conv@1.5.3 jsqr@1.4.0)
F=.deps/fonts/ChironGoRoundTC.ttf
if [ ! -f "$F" ]; then      # 51 MB，断了可以重新运行接着下
  curl -fL -C - --retry 3 -o "$F.part" 'https://raw.githubusercontent.com/google/fonts/main/ofl/chirongoroundtc/ChironGoRoundTC%5Bwght%5D.ttf'
  mv "$F.part" "$F"
fi
python -c 'import fontTools' || { echo '缺少 fonttools，请运行 python -m pip install fonttools'; exit 1; }
echo '依赖齐了。下一步：node tools/build.mjs'
