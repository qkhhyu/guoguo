/* 桌面：一颗会变身的圆。每一页是一个铺满屏幕的圆东西，没有文字，停下来会念出名字。 */
#include "ui_internal.h"

enum { P_FRIEND, P_STORY, P_STARS, P_GARDEN, P_GAME, P_ALBUM, P_SHOW, P_COUNT };      /* 晚安时间只留前两页 */
static const char *const SAY[P_COUNT] = {NULL, "听故事", "点星星", "拔萝卜", "玩游戏", "看照片", "看动画"};
static const app_def_t *const APP[P_COUNT] = {NULL, &APP_STORY, &APP_STARS, &APP_GARDEN, &APP_GAME, &APP_ALBUM, &APP_SHOW};

static lv_obj_t *pager, *dots[P_COUNT], *low;
static int last;      /* 从应用回来时停在原来那一页 */
static int pages;

static void twinkle(void *o, int32_t v) { lv_obj_set_style_opa(o, v, 0); }

static void loop(lv_obj_t *o, lv_anim_exec_xcb_t cb, int a, int b, int ms, int gap)
{
    lv_anim_t an;
    lv_anim_init(&an);
    lv_anim_set_var(&an, o);
    lv_anim_set_exec_cb(&an, cb);
    lv_anim_set_values(&an, a, b);
    lv_anim_set_duration(&an, ms);
    lv_anim_set_reverse_duration(&an, ms);
    lv_anim_set_repeat_delay(&an, gap);
    lv_anim_set_repeat_count(&an, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&an);
}

static void build(lv_obj_t *page, int i)
{
    switch (i) {
    case P_FRIEND:
        friend_create(page);
        break;
    case P_STORY: {
        ui_img(page, art(ART_HOME_MOON), 0, 0);
        static const lv_point_t AT[] = {{44, 104}, {318, 92}, {37, 220}};
        for (int k = 0; k < 3; k++) loop(ui_img(page, art(ART_STAR), AT[k].x - 18, AT[k].y - 18), twinkle, 255, 60, 700 + k * 260, 300);
        break;
    }
    case P_STARS:
        ui_img(page, art(ART_HOME_GLOBE), 0, 0);
        loop(ui_img(page, art(ART_STAR), 272, 64), twinkle, 255, 60, 760, 300);
        loop(ui_img(page, art(ART_HEART), 164, 62), ui_anim_y, 62, 48, 1000, 0);
        break;
    case P_GARDEN:
        ui_img(page, art(ART_HOME_BASKET), 0, 0);
        loop(ui_img(page, art(ART_HEART), 226, 90), ui_anim_y, 90, 78, 900, 0);
        break;
    case P_GAME: {
        ui_img(page, art(ART_HOME_BALL), 0, 0);
        loop(ui_img(page, art(ART_BUBBLE_BLUE), 40, 214), ui_anim_y, 214, 196, 1300, 0);
        loop(ui_img(page, art(ART_BUBBLE_RED), 236, 74), ui_anim_y, 74, 92, 1600, 0);
        break;
    }
    case P_ALBUM:
        photo_create(page, KIDS_PHOTO, 0);      /* 镜头里就是自己家的照片 */
        ui_img(page, art(ART_LENS_RING), 0, 0);
        break;
    case P_SHOW: {
        ui_img(page, art(ART_HOME_STAGE), 0, 0);
        ui_img(page, art(T->mini), MID - art(T->mini)->header.w / 2, 296 - art(T->mini)->header.h);
        loop(ui_img(page, art(ART_STAR), 98, 128), ui_anim_y, 128, 116, 900, 0);
        loop(ui_img(page, art(ART_STAR), 226, 118), ui_anim_y, 118, 132, 1100, 0);
        break;
    }
    default: break;
    }
}

static void mark(int index)
{
    for (int i = 0; i < P_COUNT; i++) {
        ui_show(dots[i], pages > 1 && i < pages);
        const int a = 90 + (pages - 1 - 2 * i) * 4, d = i == index ? 15 : 9;
        ui_center(dots[i], MID + 164 * lv_trigo_cos(a) / 32768, MID + 164 * lv_trigo_sin(a) / 32768, d, d);
    }
}

void home_dots(bool on)      /* 小白板挂出来时，会盖住这几个圆点的地方 */
{
    for (int i = 0; i < P_COUNT; i++) if (dots[i]) ui_show(dots[i], on && pages > 1 && i < pages);
}

static void settle(int i)
{
    last = i;
    mark(i);
    if (i != P_FRIEND) ui_hang_up();      /* 滑走了就是不想聊了，别一直听着 */
    if (S.voice == KIDS_VOICE_IDLE) H->say(i == P_FRIEND ? T->hello : SAY[i]);      /* 正在对话时不插嘴 */
}

static void tap(int i, lv_point_t p)
{
    H->sfx(KIDS_SFX_TAP);
    if (i != P_FRIEND) { ui_go(APP[i]); return; }
    friend_giggle(p);
    if (S.time_up) talk_tell("我困啦，明天再来找我玩吧");
    else if (S.offline) ui_tell_offline();
    else H->talk();
}

/* 家长入口：按住小伙伴的头顶 1.5 秒。孩子误触后还有一道乘法题。 */
static void hold(int i, lv_point_t p)
{
    if (i != P_FRIEND || p.y >= 100) return;
    ui_hang_up();
    ui_go(&APP_PARENT);
}

static void home_open(lv_obj_t *root)
{
    pages = S.time_up || ui_asleep() ? 1 : S.bedtime ? 2 : P_COUNT;
    if (last >= pages || S.voice != KIDS_VOICE_IDLE) last = P_FRIEND;      /* 换小伙伴时可能正聊着 */
    const pager_def_t def = {.count = pages, .build = build, .settle = settle, .tap = tap, .hold = hold, .hold_ms = 1500};
    for (int i = 0; i < P_COUNT; i++) dots[i] = NULL;      /* 小伙伴一创建就会来问圆点，这时还没有 */
    pager = pager_create(root, &def, last);
    for (int i = 0; i < P_COUNT; i++) dots[i] = ui_dot(root, 0, 0, 9, 9, 0xFFFFFF);
    mark(last);
    low = ui_img(root, art(ART_LOW_BATTERY), MID - 32, 12);
    home_status();
}

void home_status(void) { ui_show(low, S.st.battery >= 0 && S.st.battery <= LOW_BATTERY && !S.st.charging); }

void home_show_friend(void)
{
    if (ui_busy()) { last = P_FRIEND; return; }
    if (pager_index(pager) != P_FRIEND) { pager_goto(pager, P_FRIEND); last = P_FRIEND; mark(P_FRIEND); }
}

const app_def_t APP_HOME = {.name = "home", .open = home_open};
