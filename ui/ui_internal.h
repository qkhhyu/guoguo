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
    void (*pause)(void);            /* 有人喊小伙伴时调用，可为空 */
    void (*resume)(void);           /* 聊完了，接着刚才的继续，可为空 */
    void (*close)(void);            /* 可为空 */
    bool (*busy)(void);             /* 不碰屏幕也在玩，比如正在讲故事：返回 true 就不会睡觉。可为空 */
} app_def_t;

extern const app_def_t APP_HOME, APP_STORY, APP_STARS, APP_GARDEN, APP_GAME, APP_ALBUM, APP_SHOW, APP_PARENT;
/* 短名字只在界面内部用；链接时是带前缀的长名字，避免和固件里别的库撞名 */
#define H guoguo_ui_host
#define S guoguo_ui_state
#define T guoguo_ui_theme
#define art guoguo_ui_art
extern const kids_host_t *H;
#define LOW_BATTERY 15

typedef struct {
    bool bedtime, time_up, offline;
    kids_rest_t rest;
    bool woken;                     /* 刚睡醒，还没人接着玩 */
    kids_voice_t voice;
    int level;
    int set[KIDS_SET_COUNT];
    kids_status_t st;
} ui_state_t;
extern ui_state_t S;
static inline bool ui_asleep(void) { return S.rest >= KIDS_ASLEEP; }

/* 图片 */
bool art_bind(const void *pack);                    /* 图包和程序对不上时返回 false */
const lv_image_dsc_t *art(art_id_t id);             /* 每次要用时现取，不要留着以后用 */
void *ui_big(size_t bytes);                         /* 要一大块放图片的内存，不够就丢掉几张用不着的插画。用 H->free_big 还 */

/* 聊天时用的字 */
bool font_bind(const void *pack);
const lv_font_t *font_all(void);                    /* 常用字都有。没有字库时是 NULL */

/* 故事、照片、动画：家长自己放的，加上自带的。应用都用这一组，不直接找宿主要 */
int media_count(kids_media_t kind);
const lv_image_dsc_t *media_cover(kids_media_t kind, int index);      /* 下次再取别的图，它可能就没了。要放到屏幕上，用 photo_create */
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
lv_obj_t *ui_add_friend_button(lv_obj_t *parent, lv_event_cb_t clicked);      /* 同上，点了做别的 */
void ui_full_screen(bool on);                /* 画面要铺满：小伙伴待几秒就自己躲到屏幕下面。孩子点一下屏幕时再调用一次，它又回来待几秒。false：一直在 */
void ui_hang_up(void);                       /* 不聊了。没在聊就什么也不做 */
void ui_tell_offline(void);                  /* 说连不上网，提议离线玩法 */
void ui_tell_tired(void);                    /* 今天玩够了，请他明天再来 */
void ui_not_for_kids(void);                  /* 孩子闯进大人的地方：哄他回桌面 */
bool ui_for_adults(void);                    /* 屏幕上是给大人看的：家长设置，或者提示卡 */
lv_obj_t *ui_qr(lv_obj_t *parent, int cx, int cy, int size, const char *text);      /* 二维码，边长不超过 size */

/* 横滑页面：一次只创建当前页和相邻页 */
typedef struct {
    int count;
    void (*build)(lv_obj_t *page, int index);
    void (*settle)(int index);
    void (*tap)(int index, lv_point_t p);
    void (*hold)(int index, lv_point_t p);      /* 按住 hold_ms 毫秒，可为空 */
    int hold_ms;
    int tap_ms;                                 /* 按住这么久，没松手也算点了一下。0：等松手 */
} pager_def_t;
lv_obj_t *pager_create(lv_obj_t *parent, const pager_def_t *def, int index);
int pager_index(lv_obj_t *pager);
lv_obj_t *pager_page(lv_obj_t *pager);      /* 正在看的那一页 */
void pager_goto(lv_obj_t *pager, int index);

/* 照片和故事封面：先铺满圆屏，照片能缩成完整的一张 */
lv_obj_t *photo_create(lv_obj_t *parent, kids_media_t kind, int index);
bool photo_zoom(lv_obj_t *photo, bool whole);      /* true：缩成完整的一张；false：放回来。本来就是，或者没有别的可看，返回 false */

/* 角色主题 */
#define THEME_COUNT 3
#define ART_NONE ART_COUNT
typedef struct { art_id_t img; int16_t x, y; } ear_t;      /* 一只耳朵的图，以及耳根在图里的位置 */
typedef struct {
    const char *id, *name, *hello;
    uint32_t main, seed, mouth, tongue;
    uint32_t iris[2];                               /* 眼珠的颜色，从上到下。全黑的眼睛填 0 */
    art_id_t body, cheek, button, mini, pick;
    art_id_t night;                                 /* 夜景。没有就是 ART_NONE，由程序拼一个：星空下盖着小被子 */
    art_id_t head, quilt;                           /* 拼夜景用的头，叠在 (30, 88)；小被子上的花样。有夜景图就不用填 */
    art_id_t leaf, leaf_up, leaf_down;              /* 头顶的叶子，没有就是 ART_NONE */
    const ear_t (*ear)[2];                          /* 耳朵：平时、竖起、垂下，各分左右。没有就是 NULL */
    art_id_t cap;                                   /* 盖住耳根的头发，叠在 (96, 88)。没有就是 ART_NONE */
    art_id_t paw;                                   /* 爪子，用来举小白板、搭在被子上。没有就是 ART_NONE */
    int16_t face_y;                                 /* 眼睛的高度 */
    int16_t eye_w, eye_h;
    int16_t cheek_x;                                /* 腮红离眼睛多远 */
    int16_t ear_x, ear_y;                           /* 耳根离中线多远、多高 */
    int16_t visit_y;                                /* 在别的应用里喊它时，mini 那张图从多高开始，要露出整张脸 */
    int16_t board_y;                                /* 聊天的小白板从多高开始，不要挡住张开的嘴 */
    bool animal;                                    /* 动物的脸：眼睛多一个亮点、三瓣嘴，鼻子画在图里 */
    bool teeth;                                     /* 兔子的门牙 */
} theme_t;
extern const theme_t THEMES[THEME_COUNT];
extern const theme_t *T;            /* 当前角色 */
int theme_index(void);
bool theme_set(int index);          /* 有变化才返回 true */
int theme_find(const char *id);

/* 小伙伴 */
void friend_create(lv_obj_t *page);             /* 整屏的脸，直接画在这一页上，不再套一层，省栈 */
void friend_giggle(lv_point_t p);
lv_obj_t *friend_visit(lv_obj_t *parent);       /* 在别的应用里喊它：小小的，站在屏幕下面 */
void friend_sink(void *visit, int32_t v);       /* 往下沉多少。0 是站好，SCR 是完全看不见 */

/* 聊天时的文字。talk_ 开头的说写什么，board_tick 负责把小白板挂出来、翻页、收走 */
typedef struct { lv_obj_t *card, *text, *tail; int seen; } board_t;
void talk_start(void);                          /* 开始聊了，上次的字擦掉 */
void talk_heard(const char *text);              /* 听到孩子说了什么 */
void talk_says(const char *text);               /* 正在说哪一句 */
void talk_tell(const char *text);               /* 没在聊天也想说一句：念出来，也写出来 */
bool board_tick(board_t *b, lv_obj_t *parent, bool top);      /* 隔几十毫秒调用一次。top：挂在屏幕上面。返回现在有没有挂着 */

/* 没人玩就睡觉 */
void rest_start(void);
bool rest_wake(void);                           /* 有人来了。返回刚才是不是睡着的，是的话要重新打开桌面，换成醒着的样子 */

/* 给大人看的提示卡，画在 card 上 */
void parent_activation_card(lv_obj_t *card, const char *code);
void parent_hotspot_card(lv_obj_t *card, const char *ssid);

/* 框架通知各应用 */
void home_show_friend(void);
void home_status(void);
void home_dots(bool on);
void parent_status(void);
void parent_transfer(const char *address, const char *code);
void parent_about(const kids_about_t *info);
void parent_received(int files, int permille);
void story_progress(int permille);
void story_ended(void);
void show_ended(void);

LV_FONT_DECLARE(font_cn_20)
LV_FONT_DECLARE(font_cn_26)
LV_FONT_DECLARE(font_num_64)
