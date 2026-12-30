/* 点星星：七颗星星和爱心戴着睡帽在睡觉，点一下就醒，唱出《小星星》的下一个音，所以按什么顺序点都好听。
 * 全醒了就连成一幅画。一句歌词七个字，正好一幅画；六幅画唱完一首歌，再从头来。
 * 没有倒计时，点哪里都不算错：醒着的会跳一下、再唱一遍，空的地方也会冒小星星。手指划过去，能叫醒一串。 */
#include "ui_internal.h"

#define N 7
#define PICS 6
#define NEAR 62         /* 点偏这么多也算点中 */
#define BEAT 300        /* 连成画的时候，一拍多少毫秒 */
#define STAY 14         /* 一幅画挂多少拍。最后一幅要唱完、要送给他，多挂一会儿 */
#define STAY_LAST 24
#define PIC_X 30        /* 画放在哪里，和 art/stars.mjs 一样 */
#define PIC_Y 24

enum { SLEEP, AWAKE, HAPPY };
static const art_id_t FACE[2][3] = {{ART_STAR_SLEEP, ART_STAR_AWAKE, ART_STAR_HAPPY}, {ART_HEART_SLEEP, ART_HEART_AWAKE, ART_HEART_HAPPY}};

/* tune：这一句的七个音，0 是 do。at：睡觉的位置，按连线的先后排，正好在画的轮廓上 */
static const struct { art_id_t img; const char *say, *tune; lv_point_t at[N]; } PIC[PICS] = {
    {ART_SKY_HEART, "看，是大爱心！", "0044554", {{180, 104}, {250, 57}, {308, 126}, {180, 232}, {104, 193}, {52, 126}, {110, 57}}},
    {ART_SKY_BUNNY, "看，是小兔子！", "3322110", {{128, 226}, {94, 150}, {135, 46}, {180, 112}, {225, 46}, {266, 150}, {232, 226}}},
    {ART_SKY_CARROT, "看，是胡萝卜！", "4433221", {{91, 232}, {102, 154}, {144, 86}, {282, 89}, {210, 42}, {235, 160}, {169, 215}}},
    {ART_SKY_CAT, "看，是小猫！", "4433221", {{126, 226}, {76, 152}, {98, 64}, {180, 72}, {262, 64}, {284, 152}, {234, 226}}},
    {ART_SKY_FISH, "看，是小鱼！", "0044554", {{300, 148}, {238, 90}, {154, 88}, {62, 196}, {62, 104}, {154, 208}, {238, 206}}},
    {ART_SKY_CROWN, "哇，是皇冠！小星星唱完啦，皇冠送给你！", "3322110", {{90, 222}, {54, 112}, {128, 150}, {180, 52}, {232, 150}, {306, 112}, {270, 222}}},
};

static lv_obj_t *root_, *who[N], *line, *pic;
static lv_point_precise_t path[N + 1];
static lv_timer_t *timer;
static int turn, awake, beat, quiet;      /* 第几幅画，下次进来接着点；醒了几颗；连到第几拍；多久没人碰 */
static int note[N];                       /* 醒来时唱的哪个音，-1 是还在睡 */

static bool is_heart(int i) { return (i + turn) % 2; }
static void fade(void *o, int32_t v) { lv_obj_set_style_opa(o, v, 0); }

static void look(int i, art_id_t id)
{
    const lv_image_dsc_t *im = art(id);
    lv_image_set_src(who[i], im);
    ui_center(who[i], PIC[turn].at[i].x, PIC[turn].at[i].y, im->header.w, im->header.h);
}

static int index_of(void *o) { return (int)(intptr_t)lv_obj_get_user_data(o); }
static void hop(void *o, int32_t deg) { lv_obj_set_y(o, PIC[turn].at[index_of(o)].y - lv_obj_get_height(o) / 2 - 16 * lv_trigo_sin((int16_t)deg) / 32768); }
static void wiggle(void *o, int32_t deg) { lv_obj_set_x(o, PIC[turn].at[index_of(o)].x - lv_obj_get_width(o) / 2 + 5 * lv_trigo_sin((int16_t)(deg % 360)) / 32768); }
static void settled(lv_anim_t *a) { const int i = index_of(a->var); look(i, FACE[is_heart(i)][AWAKE]); }
static void laugh(int i)
{
    lv_anim_delete(who[i], wiggle);
    look(i, FACE[is_heart(i)][HAPPY]);
    ui_anim(who[i], hop, 0, 180, 340, 0, lv_anim_path_linear, settled);
}

/* 小星星、小爱心往四面飞 */
static void gone(lv_anim_t *a) { lv_obj_delete_async(a->var); }
static void scatter(int x, int y, bool heart, int count)
{
    const int turn_by = (int)lv_rand(0, 359);
    x -= 13;
    y -= 13;
    for (int i = 0; i < count; i++) {
        const int a = turn_by + i * 360 / count, far = (int)lv_rand(50, 78);
        lv_obj_t *o = ui_img(root_, art(heart ? ART_BIT_HEART : ART_BIT_STAR), x, y);
        ui_anim(o, ui_anim_x, x, x + far * lv_trigo_cos((int16_t)a) / 32768, 480, 0, NULL, NULL);
        ui_anim(o, ui_anim_y, y, y + far * lv_trigo_sin((int16_t)a) / 32768, 480, 0, NULL, NULL);
        ui_anim(o, fade, 255, 0, 120, 360, lv_anim_path_linear, gone);
    }
}

static void bed_time(void)      /* 下一幅画，全都睡着 */
{
    awake = beat = quiet = 0;
    lv_timer_set_period(timer, 1400);
    ui_show(pic, false);
    lv_line_set_points(line, path, 0);
    for (int i = 0; i < N; i++) {
        note[i] = -1;
        path[i] = lv_point_to_precise(&PIC[turn].at[i]);
        look(i, FACE[is_heart(i)][SLEEP]);
        ui_show(who[i], true);
        ui_anim(who[i], fade, 0, 255, 360, 260 + i * 70, NULL, NULL);
    }
    path[N] = path[0];
}

static void bounce(void *o, int32_t deg) { lv_obj_set_y(o, PIC_Y - 12 * LV_ABS(lv_trigo_sin((int16_t)(deg % 360))) / 32768); }
static void drawn(lv_anim_t *a)      /* 画全出来了，把底下的线和亮点收掉 */
{
    lv_line_set_points(line, path, 0);
    for (int i = 0; i < N; i++) ui_show(who[i], false);
    ui_anim(a->var, bounce, 0, 360, 640, 0, lv_anim_path_linear, NULL);
}

/* 全醒了：先等最后一颗跳完，再把这一句从头唱一遍，唱到谁，谁就变成亮点，和前一颗连起来 */
static void draw_picture(void)
{
    const bool last = turn == PICS - 1;
    const int k = beat++ - 2, stay = last ? STAY_LAST : STAY;
    if (k < 0) return;
    if (k < N) {
        look(k, ART_SPARK);
        H->sfx(KIDS_SFX_DO + PIC[turn].tune[k] - '0');
    }
    if (k > 0 && k <= N) lv_line_set_points(line, path, (uint32_t)k + 1);
    if (k == N + 1) {
        lv_image_set_src(pic, art(PIC[turn].img));
        lv_obj_set_y(pic, PIC_Y);
        ui_show(pic, true);
        ui_anim(pic, fade, 0, 255, 500, 0, lv_anim_path_linear, drawn);
        H->sfx(KIDS_SFX_WIN);
        H->say(PIC[turn].say);
    }
    if (k > N + 3 && k < N + stay && (last || k % 2)) {      /* 画的四周放烟花，最后一幅放得密一点 */
        const lv_point_t *p = &PIC[turn].at[lv_rand(0, N - 1)];
        scatter(p->x, p->y, k % 4 < 2, 5);
    }
    if (k == N + 1 + stay) {
        turn = (turn + 1) % PICS;
        bed_time();
    }
}

static void tick(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (awake == N) { draw_picture(); return; }
    int i = (int)lv_rand(0, N - 1);
    if (++quiet < 3) {      /* 醒了的自己也会跳一跳 */
        if (note[i] >= 0) laugh(i);
        return;
    }
    while (note[i] >= 0) i = (i + 1) % N;      /* 一会儿没人碰，睡着的就动一动，告诉孩子点这里。只说一次，不反复催 */
    ui_anim(who[i], wiggle, 0, 720, 640, 0, lv_anim_path_linear, NULL);
    if (quiet == 4) H->say(is_heart(i) ? "还有小爱心在睡觉，点点它！" : "还有小星星在睡觉，点点它！");
}

static void touched(lv_event_t *e)
{
    const bool tap = lv_event_get_code(e) == LV_EVENT_PRESSED;      /* 不是点，就是手指正划过去 */
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    quiet = 0;
    if (awake == N) {
        if (!tap) return;
        scatter(p.x, p.y, p.x % 2, 6);
        if (lv_obj_has_flag(pic, LV_OBJ_FLAG_HIDDEN)) return;      /* 正在唱，不打断它 */
        H->sfx(KIDS_SFX_STAR);
        ui_anim(pic, bounce, 0, 180, 320, 0, lv_anim_path_linear, NULL);
        return;
    }
    int hit = -1, best = tap ? NEAR * NEAR : 40 * 40;
    for (int i = 0; i < N; i++) {
        const int dx = p.x - PIC[turn].at[i].x, dy = p.y - PIC[turn].at[i].y, d = dx * dx + dy * dy;
        if (d < best && (tap || note[i] < 0)) { best = d; hit = i; }
    }
    if (hit < 0) {
        if (tap) { H->sfx(KIDS_SFX_TAP); scatter(p.x, p.y, false, 4); }
        return;
    }
    if (note[hit] < 0) note[hit] = PIC[turn].tune[awake++] - '0';
    H->sfx(KIDS_SFX_DO + note[hit]);
    laugh(hit);
    scatter(PIC[turn].at[hit].x, PIC[turn].at[hit].y, is_heart(hit), 6);
    if (awake == N) { lv_timer_set_period(timer, BEAT); lv_timer_reset(timer); }
}

static void stars_open(lv_obj_t *root)
{
    root_ = root;
    ui_img(root, art(ART_BG_DREAM), 0, 0);
    line = lv_line_create(root);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_line_width(line, 6, 0);
    lv_obj_set_style_line_color(line, lv_color_hex(0xFFF3C4), 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    pic = ui_img(root, art(PIC[turn].img), PIC_X, PIC_Y);
    for (int i = 0; i < N; i++) {
        who[i] = ui_img(root, art(ART_STAR_SLEEP), 0, 0);
        lv_obj_set_user_data(who[i], (void *)(intptr_t)i);
    }
    timer = lv_timer_create(tick, 1400, NULL);
    bed_time();
    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, touched, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(root, touched, LV_EVENT_PRESSING, NULL);
    H->say("点点星星和爱心，叫它们起床！");
    quiet = -3;      /* 刚说完，别马上又催 */
}

static void stars_pause(void) { lv_timer_pause(timer); }      /* 聊天时不插嘴 */
static void stars_resume(void) { lv_timer_resume(timer); }
static void stars_close(void)
{
    lv_timer_delete(timer);
    if (awake == N) turn = (turn + 1) % PICS;      /* 这幅已经点完了，下次从下一幅开始 */
}

const app_def_t APP_STARS = {.name = "stars", .color = 0x6A3FA6, .home_button = true, .open = stars_open, .pause = stars_pause, .resume = stars_resume, .close = stars_close};
