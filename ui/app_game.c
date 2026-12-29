/* 戳泡泡：没有倒计时，也不会输。前 5 个随便戳，之后要找指定的颜色，戳错了会告诉你这是什么颜色。 */
#include "ui_internal.h"

#define N 6
#define R 50
#define STARS 10
#define FLOOR 246      /* 泡泡不飘到返回按钮那里，免得想戳泡泡却退出了 */

typedef struct { lv_obj_t *img; float x, y, vx, vy; int color, sleep; } bubble_t;
static const art_id_t IMG[] = {ART_BUBBLE_RED, ART_BUBBLE_YELLOW, ART_BUBBLE_BLUE, ART_BUBBLE_GREEN};
static const art_id_t WANT[] = {ART_WANT_RED, ART_WANT_YELLOW, ART_WANT_BLUE, ART_WANT_GREEN};
static const uint32_t RGB[] = {0xF0574A, 0xFFC93C, 0x3E9FE0, 0x4FB862};
static const char *const NAME[] = {"红色", "黄色", "蓝色", "绿色"};

static lv_obj_t *root_, *star[STARS], *hint;
static bubble_t b[N];
static lv_timer_t *timer;
static int score, want;      /* want = -1：什么颜色都行 */

static void ask(void)
{
    static char text[64];
    lv_snprintf(text, sizeof(text), "找一找，%s的泡泡在哪里？", NAME[want]);
    H->say(text);
    lv_image_set_src(hint, art(WANT[want]));
    ui_show(hint, true);
}

static void spawn(int i, bool below)
{
    b[i].color = (int)lv_rand(0, 3);
    if (want >= 0) {      /* 保证场上总有要找的颜色 */
        bool any = false;
        for (int k = 0; k < N; k++) any |= k != i && b[k].color == want && !b[k].sleep;
        if (!any) b[i].color = want;
    }
    const int a = below ? 90 + (int)lv_rand(0, 60) - 30 : i * 360 / N;
    b[i].x = MID + 100.0f * lv_trigo_cos(a) / 32768;
    b[i].y = MID + 100.0f * lv_trigo_sin(a) / 32768;
    const int d = (int)lv_rand(0, 359);
    b[i].vx = 1.1f * lv_trigo_cos(d) / 32768;
    b[i].vy = 1.1f * lv_trigo_sin(d) / 32768;
    lv_image_set_src(b[i].img, art(IMG[b[i].color]));
    ui_show(b[i].img, true);
}

static void stars(void)
{
    for (int i = 0; i < STARS; i++) lv_image_set_src(star[i], art(i < score ? ART_STAR : ART_STAR_EMPTY));
}

static void restart(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (!timer) return;
    score = 0;
    want = -1;
    ui_show(hint, false);
    stars();
}

static void step(lv_timer_t *t)
{
    LV_UNUSED(t);
    for (int i = 0; i < N; i++) {
        if (b[i].sleep) { if (--b[i].sleep == 0) spawn(i, true); continue; }
        b[i].x += b[i].vx;
        b[i].y += b[i].vy;
        const float dx = b[i].x - MID, dy = b[i].y - MID, d2 = dx * dx + dy * dy, lim = MID - R - 4;
        if (d2 > lim * lim) {      /* 碰到圆形屏幕边缘就弹回来 */
            const float inv = 1.0f / (float)lv_sqrt32((uint32_t)d2), nx = dx * inv, ny = dy * inv, dot = b[i].vx * nx + b[i].vy * ny;
            if (dot > 0) { b[i].vx -= 2 * dot * nx; b[i].vy -= 2 * dot * ny; }
            b[i].x = MID + nx * lim;      /* 被别的泡泡挤出去也要拉回来 */
            b[i].y = MID + ny * lim;
        }
        if (b[i].y > FLOOR) { b[i].y = FLOOR; b[i].vy = -LV_ABS(b[i].vy); }
        for (int k = i + 1; k < N; k++) {      /* 泡泡之间轻轻推开，免得叠在一起戳不准 */
            if (b[k].sleep) continue;
            const float px = b[k].x - b[i].x, py = b[k].y - b[i].y, q = px * px + py * py;
            if (q < 4 * R * R && q > 1) {
                const float push = 1.6f / (float)lv_sqrt32((uint32_t)q);
                b[i].x -= px * push; b[i].y -= py * push;
                b[k].x += px * push; b[k].y += py * push;
            }
        }
        lv_obj_set_pos(b[i].img, (int)b[i].x - R, (int)b[i].y - R);
    }
}

static void touched(lv_event_t *e)
{
    LV_UNUSED(e);
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    int hit = -1;
    float best = (R + 14) * (R + 14);      /* 手指戳偏一点也算 */
    for (int i = 0; i < N; i++) {
        const float dx = b[i].x - p.x, dy = b[i].y - p.y, d = dx * dx + dy * dy;
        if (!b[i].sleep && d < best) { best = d; hit = i; }
    }
    if (hit < 0 || score >= STARS) return;
    if (want >= 0 && b[hit].color != want) {
        static char text[80];
        lv_snprintf(text, sizeof(text), "这是%s，再找找%s", NAME[b[hit].color], NAME[want]);
        H->say(text);
        b[hit].vy = -2.2f;      /* 戳错了只是把它弹开 */
        return;
    }
    const uint32_t col[] = {RGB[b[hit].color], 0xFFFFFF};
    ui_burst(root_, (int)b[hit].x, (int)b[hit].y, col, 2, 9, 62);
    H->sfx(KIDS_SFX_POP);
    ui_show(b[hit].img, false);
    b[hit].sleep = 18;
    score++;
    stars();
    if (score == STARS) {
        ui_burst(root_, MID, MID, RGB, 4, 24, 170);
        H->sfx(KIDS_SFX_WIN);
        H->say("哇，十颗星星，你真棒！");
        lv_timer_t *t = lv_timer_create(restart, 3000, NULL);
        lv_timer_set_repeat_count(t, 1);
    } else if (score >= 5) {
        want = (want + 1 + (int)lv_rand(0, 2)) % 4;
        ask();
    }
}

static void game_open(lv_obj_t *root)
{
    root_ = root;
    score = 0;
    want = -1;
    ui_img(root, art(ART_BG_BEACH), 0, 0);
    for (int i = 0; i < N; i++) {
        b[i] = (bubble_t){.img = ui_img(root, art(ART_BUBBLE_RED), 0, 0)};
        spawn(i, false);
    }
    for (int i = 0; i < STARS; i++) {
        const int a = 198 + i * 16;
        star[i] = ui_img(root, art(ART_STAR_EMPTY), MID + 158 * lv_trigo_cos(a) / 32768 - 18, MID + 158 * lv_trigo_sin(a) / 32768 - 18);
    }
    hint = ui_img(root, art(ART_WANT_RED), MID - 46, 222);      /* 小伙伴想要的颜色，从它头上冒出来 */
    ui_show(hint, false);
    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, touched, LV_EVENT_PRESSED, NULL);
    timer = lv_timer_create(step, 33, NULL);
    H->say("戳泡泡啦！");
}

static void game_close(void) { lv_timer_delete(timer); timer = NULL; }

const app_def_t APP_GAME = {.name = "game", .color = 0x4CBFCB, .home_button = true, .open = game_open, .close = game_close};
