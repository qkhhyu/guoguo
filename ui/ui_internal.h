#pragma once
#include "art_ids.h"
#include "kids_ui.h"

#define SCR 360
#define MID 180

/* 应用：同一时间只有一个打开。root 由框架创建和删除，close 里只需停掉自己的定时器和播放。 */
typedef struct {
    const char *name;
    uint32_t color;                 /* 转场颜色，0 表示用角色的颜色 */
    bool home_button;
    void (*open)(lv_obj_t *root);
    void (*pause)(void);            /* 小伙伴要说话时调用，可为空 */
    void (*resume)(void);           /* 聊完了，接着刚才的继续，可为空 */
    void (*close)(void);            /* 可为空 */
} app_def_t;

extern const app_def_t APP_HOME, APP_STORY, APP_GARDEN, APP_GAME, APP_ALBUM, APP_SHOW, APP_PARENT;
/* 短名字只在界面内部用；链接时是带前缀的长名字，避免和固件里别的库撞名 */
#define H guoguo_ui_host
#define S guoguo_ui_state
#define T guoguo_ui_theme
#define art guoguo_ui_art
extern const kids_host_t *H;
#define LOW_BATTERY 15

typedef struct {
    bool bedtime, time_up, offline;
    kids_voice_t voice;
    int level;
    int set[KIDS_SET_COUNT];
    kids_status_t st;
} ui_state_t;
extern ui_state_t S;

/* 图片 */
bool art_bind(const void *pack);                    /* 图包和程序对不上时返回 false */
const lv_image_dsc_t *art(art_id_t id);             /* 每次要用时现取，不要留着以后用 */

/* 故事、照片、动画：家长自己放的，加上自带的。应用都用这一组，不直接找宿主要 */
int media_count(kids_media_t kind);
const lv_image_dsc_t *media_cover(kids_media_t kind, int index);
void media_announce(kids_media_t kind, int index);      /* 念出它的名字 */
void media_play(kids_media_t kind, int index, kids_cmd_t cmd);
void media_view(lv_obj_t *stage, int index);            /* 把动画画面放进舞台 */

/* 基础 */
lv_obj_t *ui_layer(lv_obj_t *parent, int x, int y, int w, int h);                      /* 透明容器，不接收触摸 */
lv_obj_t *ui_dot(lv_obj_t *parent, int cx, int cy, int w, int h, uint32_t color);      /* 实心圆角块，按中心定位 */
void ui_center(lv_obj_t *o, int cx, int cy, int w, int h);
lv_obj_t *ui_img(lv_obj_t *parent, const lv_image_dsc_t *src, int x, int y);
lv_obj_t *ui_ring(lv_obj_t *parent, int cx, int cy, int d, int width, int a0, int a1, uint32_t color);
void ui_show(lv_obj_t *o, bool on);
void ui_anim(void *var, lv_anim_exec_xcb_t cb, int from, int to, int ms, int delay, lv_anim_path_cb_t path, lv_anim_completed_cb_t done);
void ui_anim_y(void *o, int32_t v);
void ui_anim_x(void *o, int32_t v);
void ui_burst(lv_obj_t *parent, int cx, int cy, const uint32_t *colors, int n_colors, int count, int reach); /* 小圆点四散 */

/* 转场：圆形光圈合上，执行 mid，再打开 */
void ui_iris(uint32_t color, void (*mid)(void));
void ui_go(const app_def_t *app);
bool ui_busy(void);
void ui_add_home_button(lv_obj_t *parent);   /* 屏幕下方探头的小伙伴，点它回桌面 */
void ui_add_friend_button(lv_obj_t *parent, lv_event_cb_t clicked);      /* 同上，点了做别的 */
void ui_not_for_kids(void);                  /* 孩子闯进大人的地方：哄他回桌面 */
lv_obj_t *ui_qr(lv_obj_t *parent, int cx, int cy, int size, const char *text);      /* 二维码，边长不超过 size */

/* 横滑页面：一次只创建当前页和相邻页 */
typedef struct {
    int count;
    void (*build)(lv_obj_t *page, int index);
    void (*settle)(int index);
    void (*tap)(int index, lv_point_t p);
    void (*hold)(int index, lv_point_t p);      /* 按住 1.5 秒，可为空 */
} pager_def_t;
lv_obj_t *pager_create(lv_obj_t *parent, const pager_def_t *def, int index);
int pager_index(lv_obj_t *pager);
void pager_goto(lv_obj_t *pager, int index);

/* 角色主题 */
#define THEME_COUNT 3
#define ART_NONE ART_COUNT
typedef struct { art_id_t img; int16_t x, y; } ear_t;      /* 一只耳朵的图，以及耳根在图里的位置 */
typedef struct {
    const char *id, *name, *hello;
    uint32_t main, seed, mouth, tongue;
    art_id_t body, peek, cheek, button, mini, pick;
    art_id_t night;                                 /* 夜景。没有就是 ART_NONE，由程序用现成的图拼一个：星空下盖着小被子 */
    art_id_t leaf, leaf_up, leaf_down;              /* 头顶的叶子，没有就是 ART_NONE */
    const ear_t (*ear)[2];                          /* 耳朵：平时、竖起、垂下，各分左右。没有就是 NULL */
    art_id_t cap;                                   /* 盖住耳根的头发，叠在 (96, 88)。没有就是 ART_NONE */
    int16_t face_y, peek_y;                         /* 眼睛的高度：整屏时，探头时 */
    int16_t ear_x, ear_y, ear_peek_y;               /* 耳根离中线多远、多高，探头时多高 */
    bool bunny;                                     /* 兔子的五官：眼睛更大更亮、三瓣嘴、门牙 */
} theme_t;
extern const theme_t THEMES[THEME_COUNT];
extern const theme_t *T;            /* 当前角色 */
int theme_index(void);
bool theme_set(int index);          /* 有变化才返回 true */
int theme_find(const char *id);

/* 小伙伴：整屏的脸 */
lv_obj_t *friend_create(lv_obj_t *parent, bool peek);
void friend_giggle(lv_point_t p);

/* 给大人看的提示卡，画在 card 上 */
void parent_activation_card(lv_obj_t *card, const char *code);
void parent_hotspot_card(lv_obj_t *card, const char *ssid);

/* 框架通知各应用 */
void home_show_friend(void);
void home_status(void);
void parent_status(void);
void parent_transfer(const char *address, const char *code);
void parent_received(int files, int permille);
void story_progress(int permille);
void story_ended(void);
void show_ended(void);

LV_FONT_DECLARE(font_cn_20)
LV_FONT_DECLARE(font_cn_26)
LV_FONT_DECLARE(font_num_64)
