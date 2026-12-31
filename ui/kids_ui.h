/* 儿童界面对外接口。电脑预览和板子固件都只通过这里和界面打交道。
 * 界面只依赖 LVGL 9.5，不依赖小智、ESP-IDF 或浏览器。所有函数都要在 LVGL 线程里调用。 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"
#include "version.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { KIDS_STORY, KIDS_PHOTO, KIDS_SHOW } kids_media_t;
typedef enum { KIDS_PLAY, KIDS_PAUSE, KIDS_STOP } kids_cmd_t;
typedef enum { KIDS_SFX_TAP, KIDS_SFX_SWIPE, KIDS_SFX_POP, KIDS_SFX_STAR, KIDS_SFX_WIN, KIDS_SFX_CURTAIN, KIDS_SFX_SHUTTER,
               KIDS_SFX_DO, KIDS_SFX_RE, KIDS_SFX_MI, KIDS_SFX_FA, KIDS_SFX_SOL, KIDS_SFX_LA } kids_sfx_t;      /* 后六个是音符，像八音盒那样叮一声。正在念话的话，先停下来 */
typedef enum { KIDS_VOICE_IDLE, KIDS_VOICE_LISTENING, KIDS_VOICE_THINKING, KIDS_VOICE_SPEAKING, KIDS_VOICE_HAPPY } kids_voice_t;
typedef enum { KIDS_AWAKE, KIDS_DIM, KIDS_ASLEEP, KIDS_OFF } kids_rest_t;      /* 有人玩；好一会儿没人碰了；小伙伴睡着了；可以关屏幕了 */
typedef enum { KIDS_SET_VOLUME, KIDS_SET_MINUTES, KIDS_SET_BEDTIME, KIDS_SET_THEME, KIDS_SET_BRIGHT, KIDS_SET_TEXT, KIDS_SET_COUNT } kids_setting_t;

/* 宿主（固件或预览程序）要提供的能力 */
typedef struct {
    void (*say)(const char *text);                                   /* 念一句话：孩子不识字，每一页都靠它说明 */
    void (*sfx)(kids_sfx_t id);
    void (*talk)(void);                                              /* 孩子点了小伙伴：没在聊就开始听，正在说就别说了、听他说，正在听就挂断 */
    void (*hang_up)(void);                                           /* 不聊了，请马上挂断。之后不要再报告这次对话的状态 */
    void (*read)(const char *tale, kids_cmd_t cmd);                  /* 讲自带的故事。进度和讲完了用下面的函数告诉界面 */

    /* 家长自己放的内容，没有就返回 0 个。自带的不用管，界面会接在后面 */
    int (*count)(kids_media_t kind);
    void (*announce)(kids_media_t kind, int index);                  /* 念出它的名字。故事没有录音时，放一小段开头代替 */
    const lv_image_dsc_t *(*cover)(kids_media_t kind, int index);    /* 故事的封面是 360×360 的圆。照片是完整的一张，短边 360，长边不超过 1080。界面会抄一份，下次要别的图时就可以丢掉 */
    void (*media)(kids_media_t kind, int index, kids_cmd_t cmd);
    void (*show_view)(lv_obj_t *stage, int index);                   /* 把动画画面放进舞台 */

    void (*setting)(kids_setting_t id, int value);
    void (*wifi_setup)(bool on);                                     /* true：打开玩具的热点来换 Wi-Fi，开好了调用 kids_ui_hotspot；false：不换了 */
    void (*transfer)(bool on);                                       /* 打开或关掉传内容的网页，开好了调用 kids_ui_transfer */
    void (*about)(void);                                             /* 家长想看版本号这些，查好了调用 kids_ui_about */
    void (*rest)(kids_rest_t state);                                 /* 没人玩了：先把屏幕调暗，到 KIDS_OFF 就关掉，还可以断电。变回 KIDS_AWAKE 是有人来了，请马上点亮 */
    void *(*alloc_big)(size_t bytes);                                /* 放图片用的大块内存，板子上是外部内存。至少按 16 字节对齐。不够就返回 NULL，界面会丢掉几张插画再来要 */
    void (*free_big)(void *);
} kids_host_t;

typedef struct {
    int battery;                    /* 0~100，读不到就是 -1 */
    bool charging;
    int minute;                     /* 今天的第几分钟，还不知道时间就是 -1 */
    int signal;                     /* Wi-Fi 信号：0 没连上，1 弱，2 一般，3 好 */
    char ssid[33];
} kids_status_t;

typedef struct {
    const char *built;              /* 这一版是什么时候做的，如 "2026-12-29 18:30" */
    const char *xiaozhi;            /* 小智的版本 */
    const char *address;            /* 玩具在家里网络上的地址，没连上是 "" */
    int card_mb;                    /* 存储卡还能放多少 MB，没插卡就是 -1 */
    bool quiet;                     /* 静音版，不会发出声音 */
} kids_about_t;

/* 图包和程序对不上时返回 false，不会崩溃。font_bin 是 tools/fonts.mjs 做的字库，没有就传 NULL，聊天时不显示文字 */
bool kids_ui_init(const kids_host_t *host, const void *art_bin, const void *font_bin);

/* 全彩色变成屏幕的颜色，解照片时用。屏幕只有六万多种颜色，直接去掉零头，天空和脸上会出现一圈圈色带；
 * 把零头按 8×8 的花纹分给旁边的点，看起来就是平滑的。插画也是这样处理的，见 tools/art.mjs。
 * rgb 是照片上从第 y 行开始的 rows 行，每行 w 个点 */
void kids_ui_dither(const uint8_t *rgb, uint16_t *out, int w, int rows, int y);

/* 宿主自己要放图片、内存又不够时调用：丢掉一张这会儿用不着的插画，下次用到会再解开。没有可丢的就返回 false */
bool kids_ui_spare(void);

/* 语音打开应用："home" "story" "stars" "garden" "game" "album" "show"。不认识的名字返回 false。 */
bool kids_ui_open(const char *app);
const char *kids_ui_current(void);

void kids_ui_voice(kids_voice_t state);       /* 对话状态，任何应用里都有效 */
void kids_ui_voice_level(int percent);        /* 说话或录音的音量 0~100，驱动嘴巴和声波 */
void kids_ui_heard(const char *text);         /* 听到孩子说了什么、小伙伴正在说哪一句，写在小白板上。先告诉界面对话状态，再告诉它文字 */
void kids_ui_says(const char *text);
void kids_ui_story_progress(int permille);    /* 故事进度 0~1000，月亮随之变圆 */
void kids_ui_media_ended(void);
const lv_image_dsc_t *kids_ui_blank_cover(void);   /* 没有封面时用的默认图 */

void kids_ui_set(kids_setting_t id, int value);
/* 给大人看的文字：配网步骤、激活码。传 NULL 关闭。
 * 孩子正在玩时先等着，回到桌面才显示；点提示下面的小伙伴可以收起来。 */
void kids_ui_notice(const char *text);
void kids_ui_activation(const char *code);      /* 第一次联网要输入的 6 位数字。用 kids_ui_notice(NULL) 关闭 */
void kids_ui_hotspot(const char *ssid);         /* 玩具的热点开好了，请大人扫码连上来选 Wi-Fi。关闭方法同上 */
void kids_ui_transfer(const char *address, const char *code);   /* 传内容的网页开好了：地址和 4 位口令。没插存储卡就两个都传 NULL；打不开就只有 address 是 NULL */
void kids_ui_received(int files, int permille);                 /* 收到了几个；正在收的那个到哪了 0~1000，没在收就是 -1 */
void kids_ui_about(const kids_about_t *info);
void kids_ui_status(const kids_status_t *st);                   /* 电量、时间、Wi-Fi。每秒告诉界面一次，没变化不会重画 */
bool kids_ui_theme(const char *id);           /* "strawberry" "cat" "bunny"。会通过 setting 回调请宿主保存 */
const char *kids_ui_theme_name(void);         /* 小伙伴的中文名，如"小草莓" */
void kids_ui_offline(bool on);                /* 断网：点小伙伴时改为提议离线玩法。正在等它回答时断了，就不等了 */
void kids_ui_bedtime(bool on);                /* 晚安时间：只留小伙伴和故事 */
void kids_ui_time_up(bool on);                /* 今天的时间用完了 */
bool kids_ui_playing(void);                   /* 正在讲故事或者放动画。没人碰屏幕，也算在玩 */
void kids_ui_in_use(void);                    /* 有别的事正忙着，比如手机在传照片：别调暗，也别睡。每秒告诉界面一次 */
void kids_ui_woken(void);                     /* 睡觉时断了电，刚被叫醒：小伙伴先笑一笑。在 kids_ui_init 之前调用 */
void kids_ui_picked_up(void);                 /* 放着没动，忽然被拿起来了：睡着就醒，屏幕暗了就变亮 */
bool kids_ui_ignored(void);                   /* 上次醒来以后没人玩，就又睡着了 */
bool kids_ui_called(void);                    /* 听见有人喊它的名字，要不要开始聊。不聊的话，该说什么界面自己会说 */

#ifdef __cplusplus
}
#endif
