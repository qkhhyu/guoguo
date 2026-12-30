/* 没人玩就睡觉：先把屏幕调暗，再过一会儿小伙伴回到桌面睡着，最后关掉屏幕。碰一下、拿起来都会醒。
 * 这里只管什么时候睡、什么时候醒；屏幕多亮、要不要断电，由宿主决定。 */
#include "ui_internal.h"

/* 多少秒没人玩 */
#define DIM 90                    /* 屏幕调暗 */
#define SLEEP (5 * 60)            /* 睡着 */
#define SLEEP_ADULTS (10 * 60)    /* 屏幕上是给大人看的：他可能正在手机上照着做 */
#define SLEEP_SOON 60             /* 晚安时间、今天玩够了；或者刚被碰醒，却没人接着玩，多半是不小心碰到的 */
#define NAP 8                     /* 睡着的样子让人看几秒，再关屏幕 */

static lv_obj_t *blanket;         /* 睡着时盖在最上面，什么也看不见，只等着有人碰 */
static uint32_t used_at, woken_at;
static bool ignored;              /* 上次醒来以后没人玩，就又睡着了 */

static void change(kids_rest_t r)
{
    if (S.rest == r) return;
    S.rest = r;
    H->rest(r);
}

bool rest_wake(void)
{
    used_at = lv_tick_get();
    S.woken = ui_asleep();
    if (!S.woken) return false;
    woken_at = used_at;
    lv_obj_delete_async(blanket);
    change(KIDS_AWAKE);
    return true;
}

static void poked(lv_event_t *e)
{
    LV_UNUSED(e);
    lv_indev_wait_release(lv_indev_active());      /* 这一下只是叫醒它，不算点了下面的东西 */
    H->sfx(KIDS_SFX_TAP);
    if (rest_wake()) ui_go(&APP_HOME);
}

static void fall_asleep(void)
{
    used_at = lv_tick_get();
    ignored = S.woken;
    S.woken = false;
    change(KIDS_ASLEEP);
    blanket = ui_layer(lv_layer_top(), 0, 0, SCR, SCR);
    lv_obj_add_flag(blanket, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(blanket, poked, LV_EVENT_PRESSED, NULL);
    ui_go(&APP_HOME);
}

static uint32_t patience(void)
{
    if (ui_for_adults()) return SLEEP_ADULTS;
    return S.bedtime || S.time_up || S.woken ? SLEEP_SOON : SLEEP;
}

static void watch(lv_timer_t *t)
{
    LV_UNUSED(t);
    const uint32_t now = lv_tick_get(), touched_at = now - lv_display_get_inactive_time(NULL);
    if (ui_asleep()) {
        if (now - used_at >= NAP * 1000) change(KIDS_OFF);
        return;
    }
    const bool busy = S.voice != KIDS_VOICE_IDLE || kids_ui_playing();
    if (busy) used_at = now;
    else if ((int32_t)(touched_at - used_at) > 0) used_at = touched_at;
    if (busy || (int32_t)(touched_at - woken_at) > 1000) S.woken = false;      /* 叫醒它的那一下不算接着玩 */
    const uint32_t idle = (now - used_at) / 1000;
    if (idle >= patience()) fall_asleep();
    else change(idle >= DIM ? KIDS_DIM : KIDS_AWAKE);
}

void rest_start(void) { lv_timer_create(watch, 100, NULL); }
void kids_ui_in_use(void) { used_at = lv_tick_get(); }
void kids_ui_woken(void)
{
    woken_at = lv_tick_get();
    S.woken = true;
}

/* 晚安时间和今天玩够了就不醒：睡觉翻个身、大人顺手拿开，都不该把孩子招过来。
 * 亮着的时候动一动不算有人玩：在包里不小心碰亮了，还是 1 分钟就睡 */
void kids_ui_picked_up(void)
{
    if (S.bedtime || S.time_up) return;
    if (S.rest == KIDS_DIM) used_at = lv_tick_get();
    if (ui_asleep() && rest_wake()) ui_go(&APP_HOME);
}
bool kids_ui_ignored(void) { return ignored; }
