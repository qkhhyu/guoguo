/* 小伙伴：整块屏幕就是它的脸。五官用基本图形实时画，不用成套的表情动图，省空间也省重绘。 */
#include "ui_internal.h"

#define SEEDS 24
#define INK 0x3A1D10

typedef struct {
    lv_obj_t *root, *head, *leaf, *eye[2], *glint[2], *joy[2], *shut[2], *smile, *mouth, *tongue, *cheek[2], *seed[SEEDS], *zzz[2];
    int fx, fy, ex, leaf_y;                 /* 脸中心、眼距、叶子高度 */
    int t, blink, blink_in, look_in, giggle;
    float gx, gy, tx, ty, lv;               /* 当前视线、目标视线、平滑后的音量 */
} friend_t;

static friend_t *active;    /* 最近创建的那个，用于响应触摸 */

static void place(friend_t *f, lv_obj_t *o, int dx, int dy, int w, int h) { ui_center(o, f->fx + dx, f->fy + dy, w, h); }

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

    /* 叶子当耳朵 */
    const lv_image_dsc_t *leaf = art(sleepy ? T->leaf_down : (listen || happy) ? T->leaf_up : T->leaf);
    if (lv_image_get_src(f->leaf) != leaf) lv_image_set_src(f->leaf, leaf);
    lv_obj_set_y(f->leaf, f->leaf_y - (speak ? lvl / 14 : 0) + (happy && (f->t / 4) % 2 ? 4 : 0));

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

lv_obj_t *friend_create(lv_obj_t *parent, bool peek)
{
    friend_t *f = lv_calloc(1, sizeof(*f));
    f->root = ui_layer(parent, 0, 0, SCR, SCR);
    const bool night = !peek && (S.bedtime || S.time_up);
    const uint32_t line = night ? 0xFFD9B0 : INK;
    if (peek) {
        ui_img(f->root, art(T->peek), 30, 170);
        f->fx = MID; f->fy = 170 + 116; f->ex = 54; f->leaf_y = 158;
    } else {
        ui_img(f->root, art(night ? T->night : T->body), 0, 0);
        f->fx = MID; f->fy = 186; f->ex = 60; f->leaf_y = -18;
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
    f->leaf = ui_img(f->root, art(T->leaf), f->fx - 120, f->leaf_y);
    if (night) {
        lv_obj_set_style_image_recolor(f->leaf, lv_color_hex(0x241B48), 0);
        lv_obj_set_style_image_recolor_opa(f->leaf, LV_OPA_50, 0);
    }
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
