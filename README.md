# 果果 guoguo

给 3-6 岁孩子的圆屏 AI 玩具。屏幕就是一颗戴着兔耳朵、会说话的小草莓（也可以换成小蓝猫或小兔子）：跟它聊天、听故事、点星星、拔萝卜、戳泡泡、看照片、看动画。

- 自带三个故事、三张图、两段动画，不插存储卡也能玩
- 聊天时，它把听到的和正在说的写在一块小白板上，不出声也看得懂；家长可以关掉
- 大人按住小伙伴的头顶 1.5 秒，答对一道乘法题，就能设置声音、亮度、时长、晚安时间，看电量，换 Wi-Fi
- 手机扫一下屏幕上的二维码，就能往玩具里放自己的故事和照片

开发：

- 在电脑上试：双击 [prototype.html](prototype.html)
- 架构设计：[docs/architecture.md](docs/architecture.md)
- 开发计划：[docs/plan.md](docs/plan.md)
- 给 AI 的开发规则：[AGENTS.md](AGENTS.md)

```
bash tools/setup.sh          装依赖（只装在项目里）
node tools/build.mjs         构建网页预览
node tools/check.mjs         自动检查界面
node tools/web.mjs           自动检查手机传内容的网页
node tools/firmware.mjs      编译固件（不烧录）
python tools/sdcard.py 文件夹  把一批故事和照片整理成存储卡的格式
```

硬件：微雪 ESP32-S3-Touch-LCD-1.85B。固件基于 [小智 xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)。
