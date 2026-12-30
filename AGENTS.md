# 果果：给 3-6 岁孩子的圆屏 AI 玩具

屏幕就是小伙伴的脸，会说话。默认是小草莓，戴着兔耳朵发箍、别着胡萝卜，也可以换成小蓝猫或小兔子。硬件是微雪 ESP32-S3-Touch-LCD-1.85B。

设计、美术、代码都由 AI 完成。人只看效果、提意见。开工前先读：

- [docs/architecture.md](docs/architecture.md)：怎么分层，改东西动哪里
- [docs/plan.md](docs/plan.md)：做到哪一步，过关标准是什么。做完一项就更新它

`docs/reference/` 是参考资料。`factory-proposal.md` 主张用微雪出厂工程做底座，**没有采纳**，但里面的玩法和测试建议有用。
`hardware.md` 把 ES8311 `0x30`、ES7210 `0x80` 标成 7-bit 地址，其实是 8-bit 写法，7-bit 是 `0x18`、`0x40`。

## 当前约定

- **声音。** 板子可以出声（2026-12-29 用户同意）。要它安静，就把 `firmware/board/config.h` 的 `GUOGUO_QUIET` 改成 1。电脑上仍然不出声：预览网页默认关声音，跑浏览器要加 `--mute-audio`。
- **烧录前必须问。** 板子的原厂固件已备份在 `backup/`（不进 git，里面有 Wi-Fi 密码），怎么还原见下面。烧录前先改 `ui/version.h` 里的版本号：有新东西加中间一位，只修问题加最后一位。家长设置的“关于”里看得到。
- **仓库是公开的。** https://github.com/qkhhyu/guoguo 谁都能看。板子的 MAC 地址、Wi-Fi、孩子说过的话和家人的信息，不写进文件，也不写进提交消息。
- **提交消息。** 只写一句中文，格式像 `feat(ui): 配网提示不再挡住孩子玩`，不写任何和 Claude 有关的内容。
- **网页预览里有的，板子上也要有。** 自带的故事、照片、动画写在 `ui/builtin.c`，图在 `art/builtin.mjs`，两边共用。不要在 `sim/` 里加只有预览才有的内容，用户会以为板子坏了。

## 改界面

1. 改 `ui/`（界面）或 `art/`（插画，SVG 代码）。
2. `node tools/build.mjs`，生成 `prototype.html`。
3. `node tools/check.mjs`，像孩子一样自动操作一遍，截图存到 `build/shots/`。
4. **打开截图看。** 检查通过不等于好看，也不等于孩子看得懂。不满意就回到第 1 步。

手机传内容的网页在 `firmware/web/transfer.html`。改完运行 `node tools/web.mjs`，它开一个假玩具，像家长一样操作一遍，同样要看截图。板子的接口变了，假玩具也要跟着改。

## 改固件

1. 改 `firmware/board/`。不要直接改 `.deps/xiaozhi`，下次构建会被覆盖；必须动小智代码时，加到 `tools/firmware.mjs` 的 `patch()`。
2. `node tools/syntax.mjs`，几十秒内只检查我们自己的文件。新加的源文件，要完整编译过一次它才查得到。
3. `node tools/firmware.mjs`，完整编译但不烧录。第一次约 20 分钟，之后只编改动的部分。电脑内存紧张时会自动减少并行；`JOBS=2` 可以再降。
4. 改了不碰硬件的函数，运行 `python tools/hosttest.py` 在电脑上对照。

烧录和还原都用 ESP-IDF 自带的 esptool，端口以实际为准：

- 烧录：在 `.deps/xiaozhi/build` 里运行 `python -m esptool --chip esp32s3 -p COM27 write-flash "@flash_args"`。不要烧 `merged-binary.bin`，它会清掉 Wi-Fi 和家长设置。
- 还原原厂：在项目根目录用 Git Bash 运行 `python -m esptool --chip esp32s3 -p COM27 write-flash 0x0 backup/original-*-20261229.bin`。星号是板子的 MAC 地址，小智云端靠它认设备，所以不写出来。

依赖都在 `.deps/`，缺了运行 `bash tools/setup.sh`。ESP-IDF 6.1.1 在 `E:\Espressif`，换位置用环境变量 `GUOGUO_IDF` 和 `GUOGUO_IDF_TOOLS`。

## 加一个应用

新建 `ui/app_xxx.c`，定义一个 `app_def_t`，登记到 `core.c` 的 `APPS`，在 `app_home.c` 加一页，在 `guoguo_board.cc` 的 `open_app` 工具里加名字，再给 `tools/check.mjs` 加检查。

要念新句子，直接写在 C 源码里，把新文件名加进 `tools/voice.py` 的 `phrases()`，再运行 `python tools/voice.py` 合成录音。漏了的话 `check.mjs` 会报。
语音包上限 4 MB，用了 2.18 MB，一分钟约 0.46 MB。
只有用 `talk_tell()` 说的话才会同时写在小白板上，别的只念不写。

## 加一个小伙伴

1. 照 `art/cat.mjs`（动物）或 `art/strawberry.mjs`（水果）画图，在 `art/ui_art.mjs` 引入。鼻子、嘴边的毛和爪子画在图里，眼睛和嘴由程序画，位置要对上。
2. 在 `ui/theme.c` 的 `THEMES` 最后加一行，`ui_internal.h` 的 `THEME_COUNT` 加一。每一项填什么，看 `theme_t` 的注释。**前后顺序不能换**，板子按顺序号记住选了谁。
3. 在 `guoguo_board.cc` 的 `change_friend` 工具、`sim/page.html` 的 `NAMES` `MAIN` `ABOUT`、`tools/check.mjs` 里加名字，再运行 `python tools/voice.py` 合成它的自我介绍。
4. 家长设置里一排放三个，再多要改 `app_parent.c` 的排法。

没有叶子填 `ART_NONE`；不画夜景图就把 `night` 填 `ART_NONE`，程序会用 `head` 那张图拼一个盖着小被子睡觉的夜景。
图包压缩存放，上限 2 MB，用了 0.96 MB，一个新小伙伴约 0.14 MB。

## 设计规则

- **一颗会变身的圆。** 桌面每一页都是一个铺满屏幕的圆东西。不画方图标，不排网格。
- 孩子不识字：操作不能靠认字，每一页停下来都要念出名字。文字只出现在三个地方：家长设置、给大人看的提示、聊天的小白板（家长可以关掉）。
- 一屏只有一个主要目标。可点的东西至少 100 像素宽（约 13 毫米），点偏一点也算。
- 孩子只用点和左右滑，没有长按、双击、小叉号。按住是留给大人的：按住头顶进家长设置，按住照片 3 秒看完整的一张。
- 没有失败、倒计时和惩罚。戳错了就告诉他这是什么。
- 小伙伴在屏幕下方，点它就回家。照片和动画要铺满屏幕，它待 4 秒就躲起来，点一下屏幕又回来。
- 在别的应用里喊它，只来一个小的，不挡住正在看的东西。点哪里都算“不聊了”，马上挂断。
- 不给小伙伴"爸爸妈妈、哥哥姐姐"之类的亲属身份。
- 角色要一眼就可爱：头大脸圆、额头高，五官靠下挤在一起，眼睛大而亮，腮红贴着眼睛，描边用柔和的颜色、不用黑色。脸画得又宽又扁、五官分得太开就会显丑。画完放大看，再和别的角色摆在一起比。

## 性能规则

- 整屏图用不透明 RGB565。半透明图片尽量小。
- 图片用 `art(编号)` 取，第一次用到时才解开，放在外部内存里，总共不超过 4 MB。不要把取到的地址留着以后用，它可能已经被换掉了。
- 照片和故事封面用 `photo_create()` 放到屏幕上。放图片的大块内存用 `ui_big()` 要，它总会给聊天和联网留 1 MB。
- 控件的指针在换页后就失效。别的任务随时会送来电量、进度之类的消息，用之前先确认画面还是那一页。
- 界面里不用 LVGL 的阴影、模糊、旋转、缩放。要立体感就画进 SVG。照片的缩放是 `ui/photo.c` 自己画的。
- LVGL 一帧最多记 32 块变化区域，超过会整屏重绘。很多小东西一起动时分批更新。
- 状态没变就不要改控件。`check.mjs` 会统计每帧重绘比例，超限就算失败。
- 同一时间只开一个应用，关闭时停掉自己的定时器和播放。

## 如实汇报

分清三件事：编译通过、电脑预览通过、真机验证通过。预览里的重绘量和光传输时间是理论值，不代表真机帧率。没上板就写"未上板验证"。
