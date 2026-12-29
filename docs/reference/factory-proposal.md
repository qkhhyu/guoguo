# 微雪 ESP32-S3-Touch-LCD-1.85B 儿童陪伴玩具开发方案

**只用现有 1.85B 开发板。以微雪官方 `examples/factory` 为唯一固件主工程，采用 ESP-IDF v5.5.4、C++、FreeRTOS、工程自带的 Brookesia 和 LVGL 9.5.0。** 先做无网可玩的互动故事，再接入小智联网对话。家庭照片、故事和视频保留在本地。使用联网功能时需要 Wi-Fi 和相应服务，玩具日常使用无需另一台设备协助计算。

本方案面向 3–6 岁儿童，依据[本地硬件说明](./ESP32-S3-Touch-LCD-1.85B.md)和[微雪出厂源码快照](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/tree/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory)编写。下文区分已存在的代码、计划开发的功能和需要实测的能力。尚未编译或上板验证。

## 1. 这块板能交付什么

| 体验 | 出厂工程已有 | 本项目要开发或验证 |
| --- | --- | --- |
| 联网自由聊天 | AIChats 支持唤醒、点击对话、语音回复和表情 | 儿童角色、回答审核、说话指示、超时退出、限制可执行动作 |
| 断网语音控制 | 离线唤醒和本地采音处理 | 增加 MultiNet 中文指令。首批做“讲故事、玩游戏、再来一次、上一首、下一首、停一下、声音小一点、回家” |
| 完全离线互动 | 触摸、传感器和本地播放器可复用 | 预录语音、分支故事、猜谜、有限轮次问答。**这块板单独无法提供实用的开放式大模型自由对话** |
| 小游戏 | 体感小球、2048、转盘 | 先改成听声找动物、倾斜小球找家。判分、鼓励和重玩都能离线运行 |
| 音频服务 | SD 卡 MP3 播放 | 故事目录、分段续播、定时停止、家长录音、联网下载及缓存 |
| 家庭相册 | SD 卡 JPEG 浏览，Badge 有网页裁剪上传 | 复用网页裁剪，增加写入 SD 相册的接口。支持一张照片搭配一段家长录音 |
| 本地短片 | 无声 AVI/MJPEG，最大帧尺寸 360×360，默认预览区 240×240 | 先验证有声 AVI，再验证小尺寸 MP4 直解 |
| 在线视频 | 现有播放器从文件读取 | 首版从家长批准的目录下载适配版，缓存完成后播放。边下边播和普通 MP4 直播放入独立实验，不能承诺任意网址、直播或高清源都能播 |

[开发板规格与示例](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/main/README_ZH.md)列出 8 MB PSRAM、16 MB Flash 和 360×360 圆屏。上电前确认扬声器已接，准备 FAT32 microSD 卡用于媒体。没有卡时保留角色主页、内置提示、触摸游戏和可用的联网对话，媒体入口给出插卡提示。板上未列出摄像头，相册按导入浏览设计。

## 2. 代码库和开发库怎么选

### 主工程与参考工程

| 仓库 | 用法 | 选择依据 |
| --- | --- | --- |
| [微雪 1.85B 出厂工程](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/README_ZH.md) | **唯一主工程**。从固定提交建开发分支 | 同一工程已经集成屏幕触摸、语音、音乐、照片、视频和体感。不需要从头拼外设驱动 |
| [微雪六个外设示例](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/tree/main/examples/esp-idf) | 独立排查触控、卡、IMU、RTC、电量和双麦 | 出现故障时可区分硬件问题和应用集成问题 |
| [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32/tree/b6e44101f14df1fbe386b6236bfab41ae0dd59b1/main/boards/waveshare/esp32-s3-touch-lcd-1.85b) | 参考语音协议和板级实现 | 该快照[要求 IDF ≥ 6.0.1](https://github.com/78/xiaozhi-esp32/blob/b6e44101f14df1fbe386b6236bfab41ae0dd59b1/main/idf_component.yml)。微雪工程已有小智组件，首版避免合并两套应用入口和依赖 |
| [乐鑫中文命令词示例](https://github.com/espressif/esp-skainet/tree/master/examples/cn_speech_commands_recognition) | 参考 MultiNet 的模型加载、指令注册和识别 | 复用现有语音前端，按 1.85B 的实际麦克风通道接入 |
| [小智服务端](https://github.com/xinnan-tech/xiaozhi-esp32-server) | 可选的协议与联调参考 | 原型可先验证已有 AIChats。该后端项目提示不宜直接用于生产，正式服务需独立评审 |

### 固件依赖

下表以工程的 [main 清单](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/main/idf_component.yml)和 [AIChats 清单](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/components/AIChats/idf_component.yml)为准。先沿用可工作的版本，首次成功构建后保存 `dependencies.lock`。

| 用途 | 库或组件 | 使用方式 |
| --- | --- | --- |
| 系统与并发 | ESP-IDF v5.5.4、FreeRTOS、CMake | C++ 管理业务，保留已有 C 驱动。队列传事件，耗时操作放工作任务 |
| 圆屏 UI | 工程内 `brookesia_core`、LVGL 9.5.0、`esp_lvgl_adapter` 0.3.2 | 保留应用生命周期和显示刷新，重做儿童主页与游戏界面 |
| 板级硬件 | `esp32_s3_touch_lcd_1_85B`、`bsp_extra`、`esp_codec_dev` 1.5.5 | 共用屏幕、触摸、音频和 SD 卡。各应用不重复初始化 I²C、I²S |
| 联网语音 | `AIChats`、仓内 `esp_xiaozhi` 0.1.1、ESP-SR 2.4.7 | 复用已接通的唤醒、回声消除和通信。新增离线命令分支 |
| 故事与音效 | `esp_audio_codec` ~2.5、`Music` | 复用 MP3 解码。故事拆成小段，用段落 ID 续播 |
| 照片与视频 | `esp_new_jpeg` 0.6.1、`avi_player`、`VideoPlayer` | 共用 JPEG 解码路径，视频优先 MJPEG + PCM。确认实际解析出的 avi_player 版本 |
| 小游戏 | LVGL 事件、定时器、QMI8658、工程内 Chipmunk2D | 听声选图用 LVGL，倾斜玩法复用 `APP_chipmunk2d` |
| 内容与配置 | SDMMC + FatFS、NVS、cJSON、[esp_http_client](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/protocols/esp_http_client.html) | SD 放内容和索引，NVS 放偏好、进度和家长设置，HTTPS 下载到临时文件 |

首版沿用现有媒体驱动，不额外引入完整音视频框架、第二套桌面或第二个语音客户端。

## 3. 代码如何组织

保留现有目录，在 `examples/factory` 内增量开发。下方标“新增”的组件是设计建议。

```text
main/main.cpp                      启动 BSP、后台服务和儿童主页
main/CMakeLists.txt                注册应用依赖
components/
  ToyHome/           新增          角色、入口、状态动画、家长入口
  ToyCore/           新增          事件队列、场景状态、音频使用权、会话编号
  ToyVoice/          新增          命令词和对话路由，适配 AIChats
  ToyContent/        新增          SD 索引、故事节点、下载、缓存校验
  ToyGames/          新增          听音选图、体感找家
  AIChats/  esp_xiaozhi/           联网对话和语音处理
  Music/  Photos/  VideoPlayer/    现有媒体模块
  app_support/  bsp_extra/         共用文件、音频和界面支持
  Settings/  Badge/                配网和网页传图参考
```

**第一处改动**在 [main/main.cpp](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/main/main.cpp) 的 `app_start()`。先保留原桌面作调试入口，精简 `apps[]`，注册 ToyHome，并在 `main/CMakeLists.txt` 添加依赖。注册应用后还需实现开机自动进入主页和统一返回行为。测试、配网和内容管理从儿童界面收起。

**模块间只传意图和结果。** 触摸、语音和故事逻辑发出同一种事件，例如 `PlayStory(id)`、`StartChat`、`Stop`。ToyCore 决定场景切换。解码、联网、读卡任务只回传状态，界面更新放到 LVGL 线程或受已有显示锁保护的回调。仅在对应场景使用视频或语音大缓冲区。

## 4. 语音、故事和游戏怎样配合

### 三种交互共用一个入口

1. **本地控制优先。** 首版点击角色才采音，停止按钮始终可用。复用 `AIChats/XiaozhiAudioProcessor.cpp` 的语音前端，把处理后的 16 kHz、16 位单声道音频按模型要求分帧交给 [MultiNet](https://docs.espressif.com/projects/esp-sr/zh_CN/latest/esp32s3/speech_command_recognition/README.html)。命中口令就在本地执行。出厂配置选了唤醒词，仍需增加命令模型、词表和识别逻辑。
2. **联网自由对话。** 在家长允许、联网正常、孩子进入聊天模式时才向服务端发送语音。先验证默认 AIChats，再按需要通过 `XiaozhiActivationClient.cpp` 与 `CONFIG_XIAOZHI_OTA_URL` 对接兼容服务。服务端在合成语音前审核回答。设备只执行允许的内容 ID 和操作，不允许语音改变家长权限。
3. **完全离线互动。** 由本地故事节点决定下一段内容。识别失败时让孩子点图，连续失败就播放示范并继续。无网时不等待云端激活，不把孩子的语音存下来等待上传。

### 首个完整玩法

孩子点角色听到“谁在叫呀”，听完猫叫，看到猫和小狗两幅大图。孩子点猫或说“小猫”，角色回答“找到了！它正躲在纸箱里”，接着播放下一段。3–4 岁用两张图，5–6 岁增加第三张图和记忆顺序。无需读字。

沿用现有目录，另外在 SD 卡创建 `toy/`。以下为新设计的单节点数据示例，文件名是占位，使用自有或已授权素材。

```json
{
  "id": "animal_01",
  "prompt": "music/animal_01.mp3",
  "choices": [
    {"word": "小猫", "image": "photo/cat.jpg", "next": "cat_found"},
    {"word": "小狗", "image": "photo/dog.jpg", "next": "try_again"}
  ],
  "timeout": "show_hint"
}
```

由 ToyContent 读取并检查资源、目标节点和路径。图片和音频都按卡根目录解析。为“小猫”“小狗”预注册命令 ID，应用只接受本题有效答案。第一轮先跑触摸版，语音词表占用和童声命中率验证后再打开语音答题。

### 音频切换是最先要解决的集成问题

[现有音频接口](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/components/bsp_extra/include/bsp_board_extra.h)已有 `MUSIC`、`RECORDER` 和 `XIAOZHI` 使用者。沿用这套互斥机制，给有声视频增加明确的使用者，所有入口都经过 ToyCore 协调。

| 事件 | 动作 |
| --- | --- |
| 听故事时点聊天 | 记住故事节点，停止并确认已释放音频，再开始收音。首版从当前短段开头恢复 |
| 正常回答结束 | 关闭对话、释放音频。只有原故事仍有效且孩子没有点停止时才恢复 |
| 点停止、回主页或切换内容 | 取消请求、清除自动续播、递增会话编号，丢弃原会话迟到的语音 |
| 视频播放时点聊天 | 首版退出视频、释放帧缓冲和音频后再开聊天。保留一键停止，暂不要求播放中持续唤醒 |
| 对话超时或断网 | 关闭会话，播放本地提示，给出“听故事”和“玩游戏”两个入口 |

## 5. 视频和联网内容的实施顺序

**第一步，复现无声视频。** 按出厂目录放入 `video/test.avi`。用 240×240、12 帧/秒的 MJPEG 短片起测，再尝试提高分辨率。起测参数是实验建议。

**第二步，补有声短片。** [video_init.c](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/components/VideoPlayer/video_init/video_init.c) 中 `audio_cb` 和 `audio_set_clock_cb` 均为 NULL。[avi_player](https://components.espressif.com/components/espressif/avi_player) 提供 MJPEG 和 PCM 帧回调。先用单声道 16 kHz、16 位 PCM 测试，核对实际组件接口和板级输出格式。回调复制音频到有界队列，播放任务写音频，以已播放采样数为时间基准。视频落后时优先丢帧，停止时清空队列并归还设备。只打开回调不能保证音画同步。

**第三步，支持在线内容。** 将家长批准的 MP3、转码短片和封面放入内容清单。设备按 HTTPS 下载到 SD 卡临时文件，检查可用空间、长度和校验值，成功后再更名入库。断网保留已有内容。首版是联网点播、缓存后看。若必须边下边看，另测分段下载、预缓冲、断流恢复和音画同步。

**第四步，实验 MP4 直接播放。** 用 [esp_extractor](https://components.espressif.com/components/espressif/esp_extractor) 拆出音视频轨，[esp_h264](https://components.espressif.com/components/espressif/esp_h264/versions/1.5.2) 软件解 H.264，`esp_audio_codec` 试解 AAC。先核对组件与 IDF v5.5.4 的兼容性，再用 320×192、低帧率、无 B 帧的 H.264 Baseline 文件测试。乐鑫 S3R8 双任务解码基准为 320×192 约 27 帧/秒、640×480 约 11 帧/秒，未计入本项目的音轨、色彩转换、缩放和实际刷屏。达不到稳定播放就保留导入时转码的路径。

## 6. 内存、升级和家长控制

- **内存按场景分配。** 360×360 RGB565 一帧约 253 KiB。当前视频代码另设 512 KiB 播放缓冲。图像和大文件缓冲优先放 PSRAM，保留内部可用的 DMA 内存。切换场景记录内部堆、PSRAM 最低剩余量和最大连续可用块，检查多次退出后能否回收。
- **先测量再改分区。** [出厂分区表](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/factory/partitions.csv) 中 `factory` 为 9.625 MiB，`model` 为 1 MiB，`assets` 为 4 MiB。加入 MultiNet 前检查模型打包大小。当前只有一个应用槽，不能直接当成可回滚的双槽 OTA。保留 Badge 数据前不要擦除或随意重分区。
- **家长管理。** 儿童界面只呈现角色和大图，家长区设置联网授权、音量上限、使用时长、内容目录和删除数据。默认不保留原始录音，照片不自动上传。明确显示收音状态并提供静音。定制网页传图时更换出厂通用热点口令，设置临时配对和自动关闭。真实儿童语音联调前先核对服务商的数据处理方式。

## 7. 开始开发与验收

在 ESP-IDF v5.5.4 的 PowerShell 终端执行以下命令。克隆到独立子目录，保留现有资料。这里只构建，不烧录。

```powershell
git clone https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B.git waveshare-185b
Set-Location waveshare-185b
git switch -c toy-prototype 5a98b8da1948340c07032a408ac0d93c47ca558f
Set-Location examples/factory
idf.py --version
idf.py set-target esp32s3
idf.py build
idf.py size
```

| 阶段 | 最小交付和验收 |
| --- | --- |
| 0 · 原厂基线 | 记录固件大小、依赖和内存。分别验证触摸、双麦、扬声器、SD、IMU、Wi-Fi 和原厂视频 |
| 1 · 离线玩法 | 断开 Wi-Fi 冷启动，完成听声选图、答错提示、下一段和重玩。无 SD 卡仍能回主页 |
| 2 · 语音切换 | 本地指令、联网问答和故事互相切换。连续切换 50 次，检查没有双重播放、卡死或持续内存下降 |
| 3 · 内容服务 | 本地照片、故事、家庭录音和短片可浏览。下载中断不影响旧内容，拔卡或损坏文件有返回路径 |
| 4 · 视频实测 | 有声 AVI 连播并记录帧率、音画漂移、峰值内存和功耗。MP4 直解、边下边播分别决定是否保留 |

**首个可用版本的验收场景**是断网也能完整玩一段互动故事，联网时点角色能插入一次对话，结束后继续故事。这个场景可同时验证儿童交互、声音切换、内容管理和网络故障处理。
