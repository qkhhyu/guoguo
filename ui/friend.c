/* 小伙伴：整块屏幕就是它的脸。五官用基本图形实时画，不用成套的表情动图，省空间也省重绘。
 * 小兔子的鼻子画在图里，在眼睛下面 20 像素；改 face_y 时要一起改图。 */
#include "ui_internal.h"

#define SEEDS 24
#define INK 0x3A1D10

enum { EAR_REST, EAR_UP, EAR_DOWN };

typedef struct {
    const theme_t *th;                      /* 创建时的角色。换角色后，旧的脸在转场盖住之前还会动几下 */
    lv_obj_t *root, *leaf, *ear[2], *eye[2], *glint[2], *joy[2], *shut[2], *smile, *mouth, *tongue, *cheek[2], *seed[SEEDS], *zzz[2];
    int fx, fy, ex, leaf_y, ear_y;          /* 脸中心、眼距、叶子高度、耳根高度 */
    int t, blink, blink_in, look_in, giggle, flick;
    float gx, gy, tx, ty, lv;               /* 当前视线、目标视线、平滑后的音量 */
} friend_t;

static friend_t *active;    /* 最近创建的那个，用于响应触摸 */

static void place(friend_t *f, lv_obj_t *o, int dx, int dy, int w, int h) { ui_center(o, f->fx + dx, f->fy + dy, w, h); }

/* 换耳朵的姿势。耳根在图里的位置：竖着 (60, 108)，垂下 (108, 38)，右耳左右对称 */
static void ear_pose(friend_t *f, int i, int pose)
{
    const lv_image_dsc_t *im = art(f->th->ear[pose][i]);
    if (lv_image_get_src(f->ear[i]) == im) return;
    const int x = pose == EAR_DOWN ? 108 : 60, y = pose == EAR_DOWN ? 38 : 108;
    lv_image_set_src(f->ear[i], im);
    lv_obj_set_pos(f->ear[i], i ? f->fx + f->th->ear_x + x - im->header.w : f->fx - f->th->ear_x - x, f->ear_y - y);
}

static void tick(lv_timer_t *tm)
{
    friend_t *f = lv_timer_get_user_data(tm);
    f->t++;
    const bool sleepy = (S.bedtime || S.time_up) && S.voice == KIDS_VOICE_IDLE && !f->giggle;
    const bool happy = S.voice == KIDS_VOICE_HAPPY || f->giggle;
    const bool listen = S.voice == KIDS_VOICE_LISTENING, think = S.voice == KIDS_VOICE_THINKING, speak = S.voice == KIDS_VOICE_SPEAKING;
    if (f->giggle) f->giggle--;
    f->lv += (S.level - f->lv) * 0.4f;

    /* 视线：平时随便看看，思考时往上看 */
    if (think) { f->tx = 9; f->ty = -13; }
    else if (listen || speak) { f->tx = 0; f->ty = 0; }
    else if (--f->look_in <= 0) {
        f->look_in = (int)lv_rand(35, 110);
        f->tx = lv_rand(0, 2) ? (float)lv_rand(0, 24) - 12 : 0;
        f->ty = lv_rand(0, 2) ? (float)lv_rand(0, 14) - 7 : 0;
    }
    f->gx += (f->tx - f->gx) * 0.3f;
    f->gy += (f->ty - f->gy) * 0.3f;

    if (--f->blink_in <= 0) { f->blink_in = (int)lv_rand(70, 150); f->blink = 5; }
    static const uint8_t OPEN[] = {100, 55, 8, 8, 55, 100};
    const int open = OPEN[f->blink];
    if (f->blink) f->blink--;

    const int eh = (listen ? 60 : 52) * open / 100, ew = listen ? 44 : 40;
    const int gx = (int)f->gx, gy = (int)f->gy;
    for (int i = 0; i < 2; i++) {
        const int side = i ? 1 : -1;
        ui_show(f->eye[i], !sleepy && !happy);
        ui_show(f->joy[i], happy);
        ui_show(f->shut[i], sleepy);
        place(f, f->eye[i], side * f->ex + gx, gy, ew, LV_MAX(eh, 7));
        ui_show(f->glint[i], open > 50);
        lv_obj_set_y(f->cheek[i], f->fy + 18 - (happy ? 6 : 0));
    }

    /* 嘴 */
    const int lvl = (int)f->lv;
    const int mw = happy ? 60 : think ? 18 : 40 + lvl / 6, mh = happy ? 38 : think ? 16 : 10 + lvl * 34 / 100;
    const bool mouth_open = happy || think || (speak && lvl > 6);
    ui_show(f->mouth, mouth_open);
    ui_show(f->smile, !mouth_open);
    if (mouth_open) {
        place(f, f->mouth, think ? 6 : 0, 36 + mh / 4, mw, mh);
        ui_center(f->tongue, mw / 2, mh, mw * 6 / 10, mh * 7 / 10);
    }

    /* 叶子：听和高兴时翘起来，困了耷拉下来 */
    if (f->leaf) {
        const lv_image_dsc_t *leaf = art(sleepy ? f->th->leaf_down : (listen || happy) ? f->th->leaf_up : f->th->leaf);
        if (lv_image_get_src(f->leaf) != leaf) lv_image_set_src(f->leaf, leaf);
        lv_obj_set_y(f->leaf, f->leaf_y - (speak ? lvl / 14 : 0) + (happy && (f->t / 4) % 2 ? 4 : 0));
    }

    /* 兔耳朵：听的时候竖起来，高兴时一扇一扇，困了垂下去，平时偶尔抖两下 */
    if (f->ear[0]) {
        if (--f->flick < 0) f->flick = (int)lv_rand(100, 220);
        const bool up = listen || (happy ? (f->t / 5) % 2 == 0 : f->flick < 5 || (f->flick >= 9 && f->flick < 14));
        ear_pose(f, 0, sleepy ? EAR_DOWN : up ? EAR_UP : EAR_REST);
        ear_pose(f, 1, sleepy ? EAR_DOWN : listen || happy ? EAR_UP : EAR_REST);
    }

    /* 屏幕边上一圈种子：听的时候跟着声音跳，想的时候绕圈跑 */
    for (int i = 0; i < SEEDS; i++) {
        ui_show(f->seed[i], listen || think);
        if (!listen && !think) continue;
        /* LVGL 一帧最多记 32 块脏区，超过就整屏重绘，所以声波分三批轮流更新 */
        if (listen && i % 3 != f->t % 3 && lv_obj_get_width(f->seed[i]) > 3) continue;
        int d;
        if (listen) {
            const int wave = lv_trigo_sin((int16_t)((i * 75 + f->t * 24) % 360)) / 328;      /* -100..100 */
            d = 7 + lvl * (100 + wave) / 1500;
        } else {
            const int gap = (f->t - i + SEEDS * 100) % SEEDS;
            d = gap < 7 ? 16 - gap * 2 : 3;
        }
        const int a = i * 360 / SEEDS - 90;
        ui_center(f->seed[i], MID + 164 * lv_trigo_cos(a) / 32768, MID + 164 * lv_trigo_sin(a) / 32768, d, d);
    }

    for (int i = 0; i < 2; i++) {
        const int phase = (f->t + i * 38) % 76;
        ui_show(f->zzz[i], sleepy && phase < 60);
        if (sleepy) lv_obj_set_pos(f->zzz[i], f->fx + 82 + phase / 3, f->fy - 44 - phase / 2);
    }
}

static void on_delete(lv_event_t *e)
{
    friend_t *f = lv_event_get_user_data(e);
    lv_timer_t *tm = lv_obj_get_user_data(f->root);
    lv_timer_delete(tm);
    if (active == f) active = NULL;
    lv_free(f);
}

/* 晚上：没有单独画夜景图的角色，用这个颜色整张调暗 */
#define DUSK 0x262054

static void darken(lv_obj_t *img, uint32_t color, lv_opa_t opa)
{
    lv_obj_set_style_image_recolor(img, lv_color_hex(color), 0);
    lv_obj_set_style_image_recolor_opa(img, opa, 0);
}

static void ears_create(friend_t *f, int y, bool night)
{
    if (!T->ear) return;
    f->ear_y = y;
    f->flick = 60;
    for (int i = 0; i < 2; i++) {
        f->ear[i] = lv_image_create(f->root);
        if (night && T->night == T->body) darken(f->ear[i], DUSK, LV_OPA_40);      /* 比脸亮一点，才看得出是垂着的耳朵 */
        else if (night) darken(f->ear[i], 0x4A2470, LV_OPA_50);
    }
}

lv_obj_t *friend_create(lv_obj_t *parent, bool peek)
{
    friend_t *f = lv_calloc(1, sizeof(*f));
    f->th = T;
    f->root = ui_layer(parent, 0, 0, SCR, SCR);
    const bool night = !peek && (S.bedtime || S.time_up);
    const uint32_t line = night ? 0xFFD9B0 : INK;
    f->fx = MID;
    if (peek) {
        ears_create(f, T->ear_peek_y, night);      /* 探头时耳朵在脑袋后面 */
        ui_img(f->root, art(T->peek), 30, 170);
        f->fy = 170 + 116; f->ex = 54; f->leaf_y = 158;
    } else {
        lv_obj_t *body = ui_img(f->root, art(night ? T->night : T->body), 0, 0);
        if (night && T->night == T->body) darken(body, DUSK, LV_OPA_60);
        f->fy = T->face_y; f->ex = 60; f->leaf_y = -18;
    }
    for (int i = 0; i < 2; i++) {
        const int side = i ? 1 : -1;
        f->cheek[i] = ui_img(f->root, art(T->cheek), f->fx + side * (f->ex + 40) - 30, 0);
        if (night) lv_obj_set_style_opa(f->cheek[i], LV_OPA_50, 0);
        f->eye[i] = ui_dot(f->root, 0, 0, 40, 52, INK);
        f->glint[i] = ui_dot(f->eye[i], 14, 15, 13, 15, 0xFFFFFF);
        f->joy[i] = ui_ring(f->root, f->fx + side * f->ex, f->fy + 10, 52, 10, 205, 335, line);
        f->shut[i] = ui_ring(f->root, f->fx + side * f->ex, f->fy - 10, 52, 9, 30, 150, line);
    }
    f->smile = ui_ring(f->root, f->fx, f->fy + 20, 48, 9, 30, 150, line);
    f->mouth = ui_dot(f->root, 0, 0, 40, 20, T->mouth);
    lv_obj_set_style_clip_corner(f->mouth, true, 0);
    f->tongue = ui_dot(f->mouth, 0, 0, 20, 10, T->tongue);
    if (T->leaf != ART_NONE) {
        f->leaf = ui_img(f->root, art(T->leaf), f->fx - 120, f->leaf_y);
        if (night) darken(f->leaf, 0x241B48, LV_OPA_50);
    }
    if (!peek) ears_create(f, T->ear_y, night);
    for (int i = 0; i < SEEDS; i++) f->seed[i] = ui_dot(f->root, 0, 0, 7, 7, T->seed);
    for (int i = 0; i < 2; i++) {
        f->zzz[i] = lv_label_create(f->root);
        lv_label_set_text_static(f->zzz[i], "z");
        lv_obj_set_style_text_font(f->zzz[i], &font_cn_26, 0);
        lv_obj_set_style_text_color(f->zzz[i], lv_color_hex(0xFFF1D6), 0);
    }
    f->blink_in = 60;
    lv_timer_t *tm = lv_timer_create(tick, 33, f);
    lv_obj_set_user_data(f->root, tm);
    lv_obj_add_event_cb(f->root, on_delete, LV_EVENT_DELETE, f);
    active = f;
    tick(tm);
    return f->root;
}

/* 摸一摸：眼睛看向手指，然后笑 */
void friend_giggle(lv_point_t p)
{
    if (!active) return;
    active->tx = LV_CLAMP(-14, (p.x - active->fx) / 8, 14);
    active->ty = LV_CLAMP(-12, (p.y - active->fy) / 8, 12);
    active->giggle = 24;
}
