/* 自带的故事、照片和动画，没插存储卡也有得玩。网页预览和板子都用这一份，两边不会不一样。
 * 排在家长自己放的后面；家长放了照片，自带的照片就不再出现。图在 art/builtin.mjs，录音由 tools/voice.py 生成。 */
#include "ui_internal.h"

#define COUNT(a) (int)(sizeof(a) / sizeof(a[0]))

static const char *const STORY[] = {"小兔子的月亮灯", "小猪盖房子", "小青蛙学唱歌"};
static const char *const TALE[] = {
    "从前，有一只小兔子，它有点怕黑。一天晚上，它提着一盏小灯笼，去找月亮。走呀走，草丛里沙沙响，是谁呀？原来是小刺猬。小刺猬说，我也怕黑，我们一起走吧。"
    "走呀走，池塘边呱呱叫，是谁呀？原来是小青蛙。它们三个手拉着手，爬上了小山坡。哇，月亮又大又圆！月亮说，别怕，每天晚上，我都陪着你们。"
    "小兔子笑了，把灯笼轻轻放在床边，睡着了。晚安，小兔子。",
    "小猪想盖一座房子。它搬来一块砖，嘿哟，又搬来一块砖，嘿哟。小鸡走过来说，我来帮你和泥巴。小狗跑过来说，我来帮你搬木头。一块，两块，三块，房子越来越高啦。"
    "突然，大风来了，呼，呼，呼。房子动了吗？一动也不动！下雨了，哗啦啦，哗啦啦。大家都躲进房子里，暖暖和和的。"
    "小猪煮了一大锅胡萝卜汤，请朋友们一起喝。小猪说，谢谢你们，有朋友真好呀。",
    "小青蛙想学唱歌。它去问小鸟，小鸟唱，啾啾啾。小青蛙跟着唱，呱。它去问小猫，小猫唱，喵喵喵。小青蛙跟着唱，呱。它去问小羊，小羊唱，咩咩咩。小青蛙还是唱，呱。"
    "小青蛙有点难过，坐在荷叶上，对着星星唱了一声，呱。星星眨眨眼睛说，真好听，这是你自己的歌呀。"
    "池塘里的青蛙都唱起来了，呱，呱，呱。整个夏天的晚上，都是它们的歌声。",
};
static const char *const PHOTO[] = {"窗边的橘猫", "生日快乐", "海边堆城堡"};
static const char *const SHOW[] = {"小鱼游啊游", "小火车出发啦"};

/* ---------- 动画：一张背景，一个会动的小东西 ---------- */
static lv_obj_t *actor;
static lv_anim_exec_xcb_t moving;

static void swim(void *o, int32_t v) { lv_obj_set_pos(o, 380 - v, 150 + 34 * lv_trigo_sin((int16_t)(v % 360)) / 32768); }
static void ride(void *o, int32_t v) { lv_obj_set_pos(o, v - 240, 190 + (v / 6) % 2); }
static void gone(lv_event_t *e) { if (lv_event_get_target(e) == actor) actor = NULL; }

static void act(lv_obj_t *stage, int i)
{
    ui_img(stage, art(ART_SHOW_0 + i), 0, 0);
    actor = ui_img(stage, art(ART_SHOW_FISH + i), 0, 0);
    lv_obj_add_event_cb(actor, gone, LV_EVENT_DELETE, NULL);
    moving = i ? ride : swim;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, actor);
    lv_anim_set_exec_cb(&a, moving);
    lv_anim_set_values(&a, i ? 90 : 60, i ? 620 : 540);
    lv_anim_set_duration(&a, 6000);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
}

/* ---------- 家长放的排在前面，自带的接在后面 ---------- */
static int own(kids_media_t k) { return H->count(k); }
/* 家长刚删掉几个时，正开着的应用还记着原来的个数。取余数，就不会超出去 */
#define BUILTIN(names) names[(i - n) % COUNT(names)]

int media_count(kids_media_t k)
{
    const int n = own(k);
    return k == KIDS_STORY ? n + COUNT(STORY) : k == KIDS_SHOW ? n + COUNT(SHOW) : n ? n : COUNT(PHOTO);
}

const lv_image_dsc_t *media_cover(kids_media_t k, int i)
{
    const int n = own(k);
    if (i < n) return H->cover(k, i);
    return art((k == KIDS_STORY ? ART_STORY_0 : ART_PHOTO_0) + (i - n) % COUNT(PHOTO));
}

void media_announce(kids_media_t k, int i)
{
    const int n = own(k);
    if (i < n) H->announce(k, i);
    else H->say(k == KIDS_STORY ? BUILTIN(STORY) : k == KIDS_PHOTO ? BUILTIN(PHOTO) : BUILTIN(SHOW));
}

void media_play(kids_media_t k, int i, kids_cmd_t cmd)
{
    const int n = own(k);
    if (i < n) { H->media(k, i, cmd); return; }
    if (k == KIDS_STORY) { H->read(BUILTIN(TALE), cmd); return; }
    lv_anim_t *a = actor ? lv_anim_get(actor, moving) : NULL;
    if (!a) return;
    if (cmd == KIDS_PLAY) lv_anim_resume(a);
    else lv_anim_pause(a);
}

void media_view(lv_obj_t *stage, int i)
{
    const int n = own(KIDS_SHOW);
    if (i < n) H->show_view(stage, i);
    else act(stage, i - n);
}
