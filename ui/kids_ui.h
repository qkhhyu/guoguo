/* 儿童界面对外接口。电脑预览和板子固件都只通过这里和界面打交道。
 * 界面只依赖 LVGL 9.5，不依赖小智、ESP-IDF 或浏览器。所有函数都要在 LVGL 线程里调用。 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { KIDS_STORY, KIDS_PHOTO, KIDS_SHOW } kids_media_t;
typedef enum { KIDS_PLAY, KIDS_PAUSE, KIDS_STOP } kids_cmd_t;
typedef enum { KIDS_SFX_TAP, KIDS_SFX_SWIPE, KIDS_SFX_POP, KIDS_SFX_STAR, KIDS_SFX_WIN, KIDS_SFX_CURTAIN, KIDS_SFX_SHUTTER } kids_sfx_t;
typedef enum { KIDS_VOICE_IDLE, KIDS_VOICE_LISTENING, KIDS_VOICE_THINKING, KIDS_VOICE_SPEAKING, KIDS_VOICE_HAPPY } kids_voice_t;
typedef enum { KIDS_SET_VOLUME, KIDS_SET_MINUTES, KIDS_SET_BEDTIME, KIDS_SET_THEME, KIDS_SET_COUNT } kids_setting_t;

/* 宿主（固件或预览程序）要提供的能力 */
typedef struct {
    void (*say)(const char *text);                                   /* 念一句话：孩子不识字，每一页都靠它说明 */
    void (*sfx)(kids_sfx_t id);
    void (*talk)(void);                                              /* 孩子点了小伙伴，请开始听 */
    int (*count)(kids_media_t kind);
    const char *(*title)(kids_media_t kind, int index);              /* 只用来念，不显示 */
    const lv_image_dsc_t *(*cover)(kids_media_t kind, int index);    /* 360×360 */
    void (*media)(kids_media_t kind, int index, kids_cmd_t cmd);
    void (*show_view)(lv_obj_t *stage, int index);                   /* 把动画画面放进舞台 */
    void (*setting)(kids_setting_t id, int value);
} kids_host_t;

/* 图包和程序对不上时返回 false，不会崩溃 */
bool kids_ui_init(const kids_host_t *host, const void *art_bin);

/* 语音打开应用："home" "story" "garden" "game" "album" "show"。不认识的名字返回 false。 */
bool kids_ui_open(const char *app);
const char *kids_ui_current(void);

void kids_ui_voice(kids_voice_t state);       /* 对话状态，任何应用里都有效 */
void kids_ui_voice_level(int percent);        /* 说话或录音的音量 0~100，驱动嘴巴和声波 */
void kids_ui_story_progress(int permille);    /* 故事进度 0~1000，月亮随之变圆 */
void kids_ui_media_ended(void);
const lv_image_dsc_t *kids_ui_blank_cover(void);   /* 没有封面时用的默认图 */

void kids_ui_set(kids_setting_t id, int value);
/* 给大人看的文字：配网步骤、激活码。传 NULL 关闭。字体由宿主提供，要包含这些字。
 * 孩子正在玩时先等着，回到桌面才显示；点提示下面的小伙伴可以收起来。 */
void kids_ui_notice(const char *text, const lv_font_t *font);
void kids_ui_activation(const char *code);      /* 第一次联网要输入的 6 位数字。用 kids_ui_notice(NULL, NULL) 关闭 */
bool kids_ui_theme(const char *id);           /* "strawberry" "persimmon" "bunny"。会通过 setting 回调请宿主保存 */
const char *kids_ui_theme_name(void);         /* 小伙伴的中文名，如"小草莓" */
void kids_ui_offline(bool on);                /* 断网：点小伙伴时改为提议离线玩法 */
void kids_ui_bedtime(bool on);                /* 晚安时间：只留小伙伴和故事 */
void kids_ui_time_up(bool on);                /* 今天的时间用完了 */

#ifdef __cplusplus
}
#endif
