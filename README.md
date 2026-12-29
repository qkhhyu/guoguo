# 果果 guoguo

给 3-6 岁孩子的圆屏 AI 玩具。屏幕就是一颗戴着兔耳朵、会说话的小草莓（也可以换成小柿子或小兔子）：跟它聊天、听故事、拔萝卜、戳泡泡、看照片。

- 在电脑上试：双击 [prototype.html](prototype.html)
- 架构设计：[docs/architecture.md](docs/architecture.md)
- 开发计划：[docs/plan.md](docs/plan.md)
- 给 AI 的开发规则：[AGENTS.md](AGENTS.md)

```
bash tools/setup.sh          装依赖（只装在项目里）
node tools/build.mjs         构建网页预览
node tools/check.mjs         自动检查界面
node tools/firmware.mjs      编译固件（不烧录）
python tools/sdcard.py       整理 SD 卡内容
```

硬件：微雪 ESP32-S3-Touch-LCD-1.85B。固件基于 [小智 xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)。
