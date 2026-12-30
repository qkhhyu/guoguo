/* 小伙伴：整块屏幕就是它的脸。五官用基本图形实时画，不用成套的表情动图，省空间也省重绘。
 * 小动物的鼻子、嘴边的毛和爪子画在图里，位置跟着 theme.c 的 face_y 走，改了要一起改图。 */
#include "ui_internal.h"

#define SEEDS 24
#define INK 0x3A1D10

enum { EAR_REST, EAR_UP, EAR_DOWN };

/* ---------- 屏幕边上一圈种子：听的时候跟着声音跳，想的时候绕圈跑 ---------- */
typedef struct { lv_obj_t *seed[SEEDS]; float lv; } ring_t;      /* lv：平滑后的音量 */

static void ring_create(ring_t *r, lv_obj_t *parent)
{
    for (int i = 0; i < SEEDS; i++) r->seed[i] = ui_dot(parent, 0, 0, 7, 7, T->seed);
}

static void ring_tick(ring_t *r, int t)
{
    const bool listen = S.voice == KIDS_VOICE_LISTENING, think = S.voice == KIDS_VOICE_THINKING;
    r->lv += (S.level - r->lv) * 0.4f;
    for (int i = 0; i < SEEDS; i++) {
        ui_show(r->seed[i], listen || think);
        if (!listen && !think) continue;
        /* LVGL 一帧最多记 32 块脏区，超过就整屏重绘，所以声波分三批轮流更新 */
        if (listen && i % 3 != t % 3 && lv_obj_get_width(r->seed[i]) > 3) continue;
        int d;
        if (listen) {
            const int wave = lv_trigo_sin((int16_t)((i * 75 + t * 24) % 360)) / 328;      /* -100..100 */
            d = 7 + (int)r->lv * (100 + wave) / 1500;
        } else {
            const int gap = (t - i + SEEDS * 100) % SEEDS;
            d = gap < 7 ? 16 - gap * 2 : 3;
        }
        const int a = i * 360 / SEEDS - 90;
        ui_center(r->seed[i], MID + 164 * lv_trigo_cos(a) / 32768, MID + 164 * lv_trigo_sin(a) / 32768, d, d);
    }
}

/* ---------- 整屏的脸 ---------- */
typedef struct {
    const theme_t *th;                      /* 创建时的角色。换角色后，旧的脸在转场盖住之前还会动几下 */
    lv_obj_t *root, *leaf, *ear[2], *cap, *eye[2], *iris[2], *pupil[2], *glint[2], *spark[2], *joy[2], *shut[2], *smile[2], *mouth, *tongue, *teeth, *cheek[2], *zzz[2];
    ring_t ring;
    board_t board;
    int fx, fy, ex, leaf_y;                 /* 脸中心、眼距、叶子高度 */
    int zx, zy;                             /* 打呼噜的 z 从哪里冒出来 */
    int t, blink, blink_in, look_in, giggle, flick;
    float gx, gy, tx, ty;                   /* 当前视线、目标视线 */
} friend_t;

static friend_t *active;    /* 最近创建的那个，用于响应触摸 */

static bool tired(void) { return S.bedtime || S.time_up || ui_asleep(); }

static void place(friend_t *f, lv_obj_t *o, int dx, int dy, int w, int h) { ui_center(o, f->fx + dx, f->fy + dy, w, h); }

/* 换耳朵的姿势，耳根不动 */
static void ear_pose(friend_t *f, int i, int pose)
{
    const ear_t *e = &f->th->ear[pose][i];
    const lv_image_dsc_t *im = art(e->img);
    if (lv_image_get_src(f->ear[i]) == im) return;
    lv_image_set_src(f->ear[i], im);
    lv_obj_set_pos(f->ear[i], f->fx + (i ? 1 : -1) * f->th->ear_x - e->x, f->th->ear_y - e->y);
}

static void tick(lv_timer_t *tm)
{
    friend_t *f = lv_timer_get_user_data(tm);
    if (f->t++ && S.rest == KIDS_OFF) return;      /* 屏幕关着就不用画了 */
    const bool sleepy = tired() && S.voice == KIDS_VOICE_IDLE && !f->giggle;
    const bool happy = S.voice == KIDS_VOICE_HAPPY || f->giggle;
    const bool listen = S.voice == KIDS_VOICE_LISTENING, think = S.voice == KIDS_VOICE_THINKING, speak = S.voice == KIDS_VOICE_SPEAKING;
    if (f->giggle) f->giggle--;
    ring_tick(&f->ring, f->t);
    home_dots(!board_tick(&f->board, f->root, false));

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

    const int eh = (f->th->eye_h + (listen ? 8 : 0)) * open / 100, ew = f->th->eye_w + (listen ? 4 : 0);
    const int gx = (int)f->gx, gy = (int)f->gy;
    for (int i = 0; i < 2; i++) {
        const int side = i ? 1 : -1;
        ui_show(f->eye[i], !sleepy && !happy);
        ui_show(f->joy[i], happy);
        ui_show(f->shut[i], sleepy);
        place(f, f->eye[i], side * f->ex + gx, gy, ew, LV_MAX(eh, 7));
        ui_show(f->glint[i], open > 50);
        if (f->spark[i]) ui_show(f->spark[i], open > 50);
        if (f->iris[i]) {
            const int iw = ew - 8, ih = LV_MAX(eh - 8, 1);
            ui_show(f->iris[i], open > 50);
            ui_center(f->iris[i], ew / 2, eh / 2, iw, ih);
            ui_center(f->pupil[i], iw / 2, ih / 2, iw * 3 / 4, ih * 4 / 5);
        }
        lv_obj_set_y(f->cheek[i], f->fy + 18 - (happy ? 6 : 0));
    }

    /* 嘴 */
    const int lvl = (int)f->ring.lv;
    const int mw = happy ? 60 : think ? 18 : 40 + lvl / 6, mh = happy ? 38 : think ? 16 : 10 + lvl * 34 / 100;
    const bool mouth_open = happy || think || (speak && lvl > 6);
    ui_show(f->mouth, mouth_open);
    for (int i = 0; i < 2; i++) if (f->smile[i]) ui_show(f->smile[i], !mouth_open);
    if (mouth_open) {
        place(f, f->mouth, think ? 6 : 0, 36 + mh / 4, mw, mh);
        ui_center(f->tongue, mw / 2, mh, mw * 6 / 10, mh * 7 / 10);
        if (f->teeth) { ui_show(f->teeth, mh > 20); ui_center(f->teeth, mw / 2, 3, 18, 14); }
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
        if (f->cap) ui_show(f->cap, !sleepy);      /* 垂下的耳朵在头发前面 */
    }

    for (int i = 0; i < 2; i++) {
        const int phase = (f->t + i * 38) % 76;
        ui_show(f->zzz[i], sleepy && phase < 60);
        if (sleepy) lv_obj_set_pos(f->zzz[i], f->fx + f->zx + phase / 3, f->fy - f->zy - phase / 2);
    }
}

static void on_delete(lv_event_t *e)
{
    lv_timer_t *tm = lv_event_get_user_data(e);
    void *data = lv_timer_get_user_data(tm);
    if (active == data) active = NULL;
    lv_timer_delete(tm);
    lv_free(data);
}

/* 每 33 毫秒动一下，删掉时一起收拾 */
static lv_obj_t *run(lv_obj_t *root, lv_timer_cb_t step, void *data)
{
    lv_timer_t *tm = lv_timer_create(step, 33, data);
    lv_obj_set_user_data(root, tm);
    lv_obj_add_event_cb(root, on_delete, LV_EVENT_DELETE, tm);
    step(tm);
    return root;
}

/* 晚上的月光：给没有夜景图的角色蒙一层淡淡的蓝 */
#define DUSK 0x4450A8
#define DUSK_OPA 64

static void darken(lv_obj_t *img, uint32_t color, lv_opa_t opa)
{
    lv_obj_set_style_image_recolor(img, lv_color_hex(color), 0);
    lv_obj_set_style_image_recolor_opa(img, opa, 0);
}

static void ears_create(friend_t *f, bool night)
{
    if (!T->ear) return;
    f->flick = 60;
    for (int i = 0; i < 2; i++) {
        f->ear[i] = lv_image_create(f->root);
        if (night) darken(f->ear[i], T->night == ART_NONE ? DUSK : 0x4A2470, T->night == ART_NONE ? DUSK_OPA : LV_OPA_50);
    }
}

/* 没有夜景图的角色：在星空下盖着小被子睡觉 */
static void tuck_in(friend_t *f)
{
    const lv_image_dsc_t *head = art(T->head);
    const int edge = 88 + (int)head->header.h - 4;      /* 被子边，盖住图的下沿 */
    ui_img(f->root, art(ART_BG_NIGHT), 0, 0);
    darken(ui_img(f->root, head, 30, 88), DUSK, DUSK_OPA);
    lv_obj_set_style_radius(ui_dot(f->root, MID, edge + 90, 340, 180, 0x5C6BC8), 70, 0);
    ui_dot(f->root, MID, edge + 15, 326, 30, 0xC7CFF5);
    static const lv_point_t QUILT[] = {{104, 54}, {142, 48}, {218, 48}, {256, 54}};
    for (int i = 0; i < 4; i++) darken(ui_img(f->root, art(T->quilt), QUILT[i].x - 20, edge + QUILT[i].y - 20), DUSK, DUSK_OPA);
    if (T->paw != ART_NONE) for (int i = 0; i < 2; i++) darken(ui_img(f->root, art(T->paw), (i ? 250 : 110) - 30, edge + 10 - 24), DUSK, DUSK_OPA);
}

lv_obj_t *friend_create(lv_obj_t *parent)
{
    friend_t *f = lv_calloc(1, sizeof(*f));
    f->th = T;
    f->root = ui_layer(parent, 0, 0, SCR, SCR);
    const bool night = tired(), tucked = night && T->night == ART_NONE;
    const uint32_t line = night && !tucked ? 0xFFD9B0 : INK;      /* 夜景图的脸是暗的，要用亮线条 */
    f->fx = MID; f->fy = T->face_y; f->ex = 60; f->leaf_y = -18;
    f->zx = tucked ? 108 : 82; f->zy = tucked ? 104 : 44;
    if (tucked) tuck_in(f);
    else ui_img(f->root, art(night ? T->night : T->body), 0, 0);
    for (int i = 0; i < 2; i++) {
        const int side = i ? 1 : -1;
        f->cheek[i] = ui_img(f->root, art(T->cheek), f->fx + side * (f->ex + T->cheek_x) - 30, 0);
        if (night && !tucked) lv_obj_set_style_opa(f->cheek[i], LV_OPA_50, 0);
        f->eye[i] = ui_dot(f->root, 0, 0, T->eye_w, T->eye_h, INK);
        if (T->iris[0]) {
            f->iris[i] = ui_dot(f->eye[i], 0, 0, 1, 1, T->iris[0]);
            lv_obj_set_style_bg_grad_color(f->iris[i], lv_color_hex(T->iris[1]), 0);
            lv_obj_set_style_bg_grad_dir(f->iris[i], LV_GRAD_DIR_VER, 0);
            f->pupil[i] = ui_dot(f->iris[i], 0, 0, 1, 1, INK);
        }
        f->glint[i] = T->animal ? ui_dot(f->eye[i], T->eye_w / 2 - 7, T->eye_h / 2 - 10, 18, 20, 0xFFFFFF) : ui_dot(f->eye[i], 14, 15, 13, 15, 0xFFFFFF);
        if (T->animal) f->spark[i] = ui_dot(f->eye[i], T->eye_w / 2 + 9, T->eye_h / 2 + 12, 9, 9, 0xFFFFFF);
        f->joy[i] = ui_ring(f->root, f->fx + side * f->ex, f->fy + 10, 52, 10, 205, 335, line);
        f->shut[i] = ui_ring(f->root, f->fx + side * f->ex, f->fy - 10, 52, 9, 30, 150, line);
    }
    if (T->animal) for (int i = 0; i < 2; i++) f->smile[i] = ui_ring(f->root, f->fx + (i ? 11 : -11), f->fy + 29, 28, 6, 0, 180, line);
    else f->smile[0] = ui_ring(f->root, f->fx, f->fy + 20, 48, 9, 30, 150, line);
    f->mouth = ui_dot(f->root, 0, 0, 40, 20, T->mouth);
    lv_obj_set_style_clip_corner(f->mouth, true, 0);
    f->tongue = ui_dot(f->mouth, 0, 0, 20, 10, T->tongue);
    if (T->teeth) {
        f->teeth = ui_dot(f->mouth, 0, 0, 18, 14, 0xFFFFFF);
        lv_obj_set_style_radius(f->teeth, 4, 0);
    }
    if (T->leaf != ART_NONE) {
        f->leaf = ui_img(f->root, art(T->leaf), f->fx - 120, f->leaf_y);
        if (night) darken(f->leaf, 0x241B48, LV_OPA_50);
    }
    ears_create(f, night);
    if (T->cap != ART_NONE) {
        f->cap = ui_img(f->root, art(T->cap), 96, 88);
        if (night) darken(f->cap, DUSK, DUSK_OPA);
    }
    ring_create(&f->ring, f->root);
    for (int i = 0; i < 2; i++) {
        f->zzz[i] = lv_label_create(f->root);
        lv_label_set_text_static(f->zzz[i], "z");
        lv_obj_set_style_text_font(f->zzz[i], &font_cn_26, 0);
        lv_obj_set_style_text_color(f->zzz[i], lv_color_hex(0xFFF1D6), 0);
    }
    f->blink_in = 60;
    if (S.woken) f->giggle = 40;      /* 刚睡醒，先笑一笑 */
    active = f;
    return run(f->root, tick, f);
}

/* 摸一摸：眼睛看向手指，然后笑 */
void friend_giggle(lv_point_t p)
{
    if (!active) return;
    active->tx = LV_CLAMP(-14, (p.x - active->fx) / 8, 14);
    active->ty = LV_CLAMP(-12, (p.y - active->fy) / 8, 12);
    active->giggle = 24;
}

/* ---------- 在别的应用里喊它：从屏幕下面跳上来一个小的，正在看的画面不会被挡住 ---------- */
typedef struct { lv_obj_t *img; ring_t ring; board_t board; int y, sink, t; } visit_t;      /* sink：还差多少才站到位 */

static void visit_tick(lv_timer_t *tm)
{
    visit_t *v = lv_timer_get_user_data(tm);
    ring_tick(&v->ring, ++v->t);
    board_tick(&v->board, lv_obj_get_parent(v->img), true);
    const int hop = S.voice == KIDS_VOICE_HAPPY ? 16 * LV_ABS(lv_trigo_sin((int16_t)(v->t * 20 % 360))) / 32768 : S.voice == KIDS_VOICE_SPEAKING ? (int)v->ring.lv / 8 : 0;
    lv_obj_set_y(v->img, v->y + v->sink - hop);
}

lv_obj_t *friend_visit(lv_obj_t *parent)
{
    visit_t *v = lv_calloc(1, sizeof(*v));
    lv_obj_t *root = ui_layer(parent, 0, 0, SCR, SCR);
    v->y = T->visit_y;
    v->sink = SCR;
    ring_create(&v->ring, root);
    v->img = ui_img(root, art(T->mini), MID - art(T->mini)->header.w / 2, SCR);
    return run(root, visit_tick, v);
}

void friend_sink(void *visit, int32_t v) { ((visit_t *)lv_timer_get_user_data(lv_obj_get_user_data(visit)))->sink = v; }
