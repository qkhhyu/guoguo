/* 拔萝卜：点绿叶子，拔三下就能拔出一根胡萝卜，小兔子吃五根就饱了，再来一轮。没有倒计时，也不会输。
 * 每一轮有一片叶子下面藏着小地鼠，拔出来吓一跳。 */
#include "ui_internal.h"

#define SPOTS 3
#define PULLS 3         /* 拔几下能出来 */
#define FULL 5          /* 吃几根就饱 */
#define REST 150        /* 埋在土里时，胡萝卜图的高度 */
#define UNDER 250       /* 土面以下，看不见 */
#define MOLE_Y 114      /* 小地鼠趴在坑边，爪子刚好搭在土上 */
#define BUNNY_Y 22
#define BUNNY_TOP 34    /* 小兔子耳朵尖 */

typedef struct { lv_obj_t *img; int x, pulls; bool busy; } spot_t;
static spot_t spot[SPOTS];
static lv_obj_t *root_, *bunny, *slot[FULL];
static lv_timer_t *timer;
static int pulled, eaten, mole_at, quiet;      /* 这一轮拔出几根、吃了几根；第几根换成小地鼠，-1 表示出来过了；多久没人碰 */

static const uint32_t DIRT[] = {0x9A6236, 0xB67C48}, CRUMB[] = {0xFF8B2C, 0x8CC95C, 0xFFB15E};
static const char *const COUNT[FULL] = {"一根！", "两根！", "三根！", "四根！", "五根胡萝卜，小兔子吃饱啦！"};

static void hop(void *o, int32_t deg) { lv_obj_set_y(o, BUNNY_Y - 20 * LV_ABS(lv_trigo_sin((int16_t)(deg % 360))) / 32768); }
static void wiggle(void *o, int32_t deg)
{
    const spot_t *s = lv_obj_get_user_data(o);
    lv_obj_set_x(o, s->x - lv_obj_get_width(o) / 2 + 5 * lv_trigo_sin((int16_t)(deg % 360)) / 32768);
}

static void grown(lv_anim_t *a) { ((spot_t *)lv_obj_get_user_data(a->var))->busy = false; }

/* 从土里长出新的叶子 */
static void grow(spot_t *s, int delay)
{
    s->busy = true;
    s->pulls = 0;
    lv_anim_delete(s->img, ui_anim_x);      /* 飞向小兔子的横向动画可能还差最后一步，不删会把它拉到中间去 */
    lv_anim_delete(s->img, wiggle);
    lv_image_set_src(s->img, art(ART_CARROT_BIG));
    lv_obj_set_pos(s->img, s->x - 48, UNDER);
    ui_anim(s->img, ui_anim_y, UNDER, REST, 420, delay, lv_anim_path_overshoot, grown);
}

static void again(lv_anim_t *a)
{
    LV_UNUSED(a);
    for (int i = 0; i < FULL; i++) lv_image_set_src(slot[i], art(ART_CARROT_EMPTY));
    pulled = eaten = 0;
    mole_at = (int)lv_rand(1, 3);
}

static void munch(lv_anim_t *a)
{
    spot_t *s = lv_obj_get_user_data(a->var);
    ui_burst(root_, MID, 150, CRUMB, 3, 8, 56);
    lv_image_set_src(slot[eaten], art(ART_CARROT));
    H->say(COUNT[eaten++]);
    H->sfx(eaten == FULL ? KIDS_SFX_WIN : KIDS_SFX_STAR);
    if (eaten == FULL) ui_anim(bunny, hop, 0, 900, 2400, 200, lv_anim_path_linear, again);
    else ui_anim(bunny, hop, 0, 180, 300, 0, lv_anim_path_linear, NULL);
    grow(s, 500);
}

static void mole_gone(lv_anim_t *a) { grow(lv_obj_get_user_data(a->var), 300); }

/* 冒出来以后左右看看，再缩回去。新动画会顶掉同一方向的旧动画，所以要等冒完再开始 */
static void mole_up(lv_anim_t *a)
{
    ui_anim(a->var, wiggle, 0, 720, 900, 200, lv_anim_path_linear, NULL);
    ui_anim(a->var, ui_anim_y, MOLE_Y, UNDER, 360, 1900, lv_anim_path_ease_in, mole_gone);
}

static void pull(spot_t *s)
{
    if (s->busy || pulled >= FULL) return;
    lv_anim_delete(s->img, wiggle);
    lv_obj_set_x(s->img, s->x - 48);
    ui_burst(root_, s->x, 228, DIRT, 2, 6, 44);
    H->sfx(KIDS_SFX_POP);
    const int y = lv_obj_get_y(s->img);
    if (++s->pulls < PULLS) {
        ui_anim(s->img, ui_anim_y, y, REST - s->pulls * 28, 260, 0, lv_anim_path_overshoot, NULL);
        H->say("嘿哟！");
        return;
    }
    s->busy = true;
    if (pulled == mole_at) {
        mole_at = -1;
        lv_image_set_src(s->img, art(ART_MOLE));
        lv_obj_set_x(s->img, s->x - 50);
        ui_anim(s->img, ui_anim_y, 190, MOLE_Y, 320, 0, lv_anim_path_overshoot, mole_up);
        H->say("哎呀，是小地鼠！");
        return;
    }
    pulled++;
    ui_anim(s->img, ui_anim_x, s->x - 48, MID - 48, 480, 0, lv_anim_path_ease_in_out, NULL);
    ui_anim(s->img, ui_anim_y, y, 74, 480, 0, lv_anim_path_ease_out, munch);
}

static void touched(lv_event_t *e)
{
    LV_UNUSED(e);
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    quiet = 0;
    int hit = 0;
    for (int i = 1; i < SPOTS; i++) if (LV_ABS(p.x - spot[i].x) < LV_ABS(p.x - spot[hit].x)) hit = i;
    const int top = spot[hit].busy ? REST : lv_obj_get_y(spot[hit].img);
    if (p.y > top - 14 && p.y < 300) { pull(&spot[hit]); return; }
    if (p.y < BUNNY_TOP || LV_ABS(p.x - MID) > 70 || pulled >= FULL || lv_anim_get(bunny, hop)) return;
    ui_anim(bunny, hop, 0, 180, 300, 0, lv_anim_path_linear, NULL);
    H->sfx(KIDS_SFX_TAP);
    H->say("我想吃胡萝卜，点点绿叶子！");
}

/* 一会儿没人碰，就轮流晃一晃叶子，告诉孩子点这里 */
static void hint(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (++quiet < 2) return;
    spot_t *s = &spot[quiet % SPOTS];
    if (!s->busy) ui_anim(s->img, wiggle, 0, 720, 640, 0, lv_anim_path_linear, NULL);
}

static void garden_open(lv_obj_t *root)
{
    root_ = root;
    quiet = 0;
    ui_img(root, art(ART_BG_GARDEN), 0, 0);
    bunny = ui_img(root, art(ART_BUNNY), MID - 65, BUNNY_Y);
    lv_obj_t *above = ui_layer(root, 0, 0, SCR, UNDER);      /* 超出它下边的部分看不见，就像埋在土里 */
    for (int i = 0; i < SPOTS; i++) {
        spot[i] = (spot_t){.x = 76 + i * 104, .img = ui_img(above, art(ART_CARROT_BIG), 0, 0)};
        lv_obj_set_user_data(spot[i].img, &spot[i]);
        ui_img(root, art(ART_MOUND), spot[i].x - 58, 214);
        grow(&spot[i], 300 + i * 160);
    }
    for (int i = 0; i < FULL; i++) {
        const int a = 234 + i * 18;
        slot[i] = ui_img(root, art(ART_CARROT_EMPTY), MID + 156 * lv_trigo_cos(a) / 32768 - 20, MID + 156 * lv_trigo_sin(a) / 32768 - 20);
    }
    again(NULL);
    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, touched, LV_EVENT_PRESSED, NULL);
    timer = lv_timer_create(hint, 1400, NULL);
    H->say("拔萝卜啦，点点绿叶子！");
}

static void garden_close(void) { lv_timer_delete(timer); }

const app_def_t APP_GARDEN = {.name = "garden", .color = 0x7CBF4E, .home_button = true, .open = garden_open, .close = garden_close};
