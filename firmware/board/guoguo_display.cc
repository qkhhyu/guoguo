#include "guoguo_display.h"
#include "application.h"
#include "board.h"
#include "built.h"
#include "config.h"
#include "content.h"
#include "flash_data.h"
#include "guoguo_codec.h"
#include "media_player.h"
#include "nap.h"
#include "sensors.h"
#include "settings.h"
#include "transfer.h"

#include <esp_app_desc.h>
#include <esp_core_dump.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_vfs_fat.h>
#include <esp_wifi.h>
#include <ssid_manager.h>
#include <wifi_manager.h>

#include <algorithm>
#include <cstring>
#include <ctime>
#include <utility>

#define TAG "GuoguoDisplay"

static constexpr int kTickMs = 50;
// 亮度存在小智自己的 display/brightness 里，这样说“亮一点”和在设置里调是同一个值
static constexpr const char* kSettingKeys[KIDS_SET_COUNT] = {"volume", "minutes", "bedtime", "friend", nullptr, "text"};
static GuoguoDisplay* self;      // 界面的回调是 C 函数，靠它找到对象

// 出错重启过几次，最后一次停在哪里。每分钟写进日志，插上电脑就看得到，不用重新开机。整个现场怎么看，见 AGENTS.md
static std::string Crashes() {
    Settings s("guoguo", true);
    const int why = esp_reset_reason();
    int times = s.GetInt("crashes", 0);
    for (int bad : {ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_BROWNOUT, ESP_RST_CPU_LOCKUP}) if (why == bad) s.SetInt("crashes", ++times);
    std::string text = "Reset reason " + std::to_string(why) + ", crashed " + std::to_string(times) + " times";
    auto last = std::make_unique<esp_core_dump_summary_t>();
    if (esp_core_dump_image_check() != ESP_OK || esp_core_dump_get_summary(last.get()) != ESP_OK) return text;
    text = text + ", last in " + last->exc_task;
    for (uint32_t i = 0; i < last->exc_bt_info.depth; i++) {
        char pc[12];
        snprintf(pc, sizeof(pc), " 0x%08x", static_cast<unsigned>(last->exc_bt_info.bt[i]));
        text += pc;
    }
    return text;
}

GuoguoDisplay::GuoguoDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch, Sensors& sensors) : sensors_(sensors) {
    self = this;
    width_ = DISPLAY_WIDTH;
    height_ = DISPLAY_WIDTH;

    lv_init();
    lvgl_port_cfg_t port = ESP_LVGL_PORT_INIT_CONFIG();
    port.task_priority = 1;
    port.task_affinity = 1;
    port.task_stack = 8 * 1024;      // 放内部内存：设置要写 Flash，期间不能用外部内存的栈
    ESP_ERROR_CHECK(lvgl_port_init(&port));

    lvgl_port_display_cfg_t cfg = {};
    cfg.io_handle = io;
    cfg.panel_handle = panel;
    cfg.buffer_size = static_cast<uint32_t>(width_ * 24);
    cfg.double_buffer = true;      // 一块在传屏幕时画另一块；共占约 34 KB 内部内存
    cfg.hres = static_cast<uint32_t>(width_);
    cfg.vres = static_cast<uint32_t>(height_);
    cfg.color_format = LV_COLOR_FORMAT_RGB565;
    cfg.flags.buff_dma = 1;
    cfg.flags.swap_bytes = 1;
    lv_display_ = lvgl_port_add_disp(&cfg);
    if (!lv_display_) {
        ESP_LOGE(TAG, "Failed to add display");
        return;
    }
    if (touch) {
        lvgl_port_touch_cfg_t tc = {};
        tc.disp = lv_display_;
        tc.handle = touch;
        touch_ = lvgl_port_add_touch(&tc);
    }
}

bool GuoguoDisplay::Lock(int timeout_ms) { return lvgl_port_lock(timeout_ms); }
void GuoguoDisplay::Unlock() { lvgl_port_unlock(); }

// 讲故事。同一个故事暂停后再放，从原处接着讲
void GuoguoDisplay::Play(const std::string& path, kids_cmd_t cmd) {
    if (cmd == KIDS_PAUSE) {
        media_->PauseStory();
    } else if (cmd == KIDS_STOP) {
        playing_.clear();
        media_->StopStory();
    } else if (playing_ == path) {
        media_->ResumeStory();
    } else {
        playing_ = path;
        media_->PlayStory(path);
    }
}

kids_host_t GuoguoDisplay::MakeHost() {
    kids_host_t h = {};
    h.say = [](const char* text) {
        if (text[0] && self->voice_ == KIDS_VOICE_IDLE) self->media_->Say(text);
    };
    h.sfx = [](kids_sfx_t id) {
        // 从多高滑到多高、多少毫秒。小喇叭发不好低音，都不低于 500 Hz
        static constexpr int kTone[][3] = {{520, 760, 70}, {600, 900, 90}, {500, 1300, 80}, {880, 1320, 160}, {520, 1050, 420}, {900, 500, 260}, {1500, 700, 50}};
        static constexpr int kNote[] = {523, 587, 659, 698, 784, 880};      // do re mi fa sol la
        if (id >= KIDS_SFX_DO) self->media_->Note(kNote[id - KIDS_SFX_DO]);
        else self->media_->Beep(kTone[id][0], kTone[id][1], kTone[id][2]);
    };
    h.talk = [] { self->Talk(); };
    h.hang_up = [] { self->EndChat(); };
    h.read = [](const char* tale, kids_cmd_t cmd) { self->Play(MediaPlayer::ClipPath(tale), cmd); };
    h.count = [](kids_media_t k) { return k == KIDS_STORY ? self->content_->stories() : k == KIDS_PHOTO ? self->content_->photos() : 0; };
    h.announce = [](kids_media_t k, int i) {
        if (self->voice_ != KIDS_VOICE_IDLE) return;
        const std::string& path = k == KIDS_STORY ? self->content_->story(i) : self->content_->photo(i);
        self->media_->Announce(Content::Title(path), k == KIDS_STORY ? path : "");
    };
    h.cover = [](kids_media_t k, int i) -> const lv_image_dsc_t* {
        std::string path = k == KIDS_STORY ? self->content_->story(i) : self->content_->photo(i);
        if (k == KIDS_STORY) path = path.substr(0, path.rfind('.')) + ".jpg";
        const lv_image_dsc_t* img = self->content_->Image(path);
        return img ? img : kids_ui_blank_cover();
    };
    h.media = [](kids_media_t k, int i, kids_cmd_t cmd) { if (k == KIDS_STORY) self->Play(self->content_->story(i), cmd); };
    h.show_view = [](lv_obj_t*, int) {};
    h.setting = [](kids_setting_t id, int value) { self->ChangeSetting(id, value); };
    h.wifi_setup = [](bool on) {
        if (on) {
            if (self->on_wifi_setup) self->on_wifi_setup();
            return;
        }
        self->CloseHotspot();
    };
    h.transfer = [](bool on) {
        self->transfer_wanted_ = on;
        Application::GetInstance().Schedule([on] { self->SwitchTransfer(on); });
    };
    h.about = [] { Application::GetInstance().Schedule([] { self->ReportAbout(); }); };
    h.rest = [](kids_rest_t state) {
        self->rest_ = state;
        auto* light = Board::GetInstance().GetBacklight();
        if (state == KIDS_AWAKE) light->RestoreBrightness();
        else light->SetBrightness(state == KIDS_OFF ? 0 : std::min<uint8_t>(12, light->brightness()));
        ESP_LOGI(TAG, "Rest %d", state);
    };
    h.alloc_big = [](size_t bytes) {      // 界面要内存，先请存着的照片让位
        void* p = Content::Alloc(bytes);
        while (!p && self->content_->Drop()) p = Content::Alloc(bytes);
        return p;
    };
    h.free_big = [](void* p) { heap_caps_free(p); };
    return h;
}

void GuoguoDisplay::SetupUI() {
    Display::SetupUI();
    if (!lv_display_) return;
    codec_ = static_cast<GuoguoCodec*>(Board::GetInstance().GetAudioCodec());
    content_ = std::make_unique<Content>();
    if (content_->Mount()) content_->Use(content_->Scan());
    transfer_ = std::make_unique<Transfer>(content_->card());
    media_ = std::make_unique<MediaPlayer>(codec_);
    media_->on_progress = [this](int p) { progress_ = p; };
    media_->on_ended = [this] { ended_ = true; };
    crashes_ = Crashes();
    {
        Settings s("guoguo", false);
        for (int i = 0; i < KIDS_SET_COUNT; i++) if (kSettingKeys[i]) settings_[i] = s.GetInt(kSettingKeys[i], settings_[i]);
        used_seconds_ = s.GetInt("used", 0);
        used_day_ = s.GetInt("day", -1);
        settings_[KIDS_SET_BRIGHT] = Settings("display").GetInt("brightness", 75);
    }
    // 断网开机，时钟芯片也没走，就不知道今天是哪天。先当新的一天，不能因为昨天玩满了就什么都打不开
    day_known_ = time(nullptr) > 1735689600;
    if (!day_known_) std::swap(owed_seconds_, used_seconds_);
    codec_->SetMaxVolume(settings_[KIDS_SET_VOLUME]);

    DisplayLockGuard lock(this);
    lv_display_set_theme(lv_display_, nullptr);
    static kids_host_t host;
    host = MakeHost();
    lv_rand_set_seed(esp_random());
    const int64_t begin = esp_timer_get_time();
    const bool woken = esp_reset_reason() == ESP_RST_DEEPSLEEP;
    if (woken) kids_ui_woken();
    const uint8_t* art = MapPartition("art", "ART2");
    if (!art || !kids_ui_init(&host, art, MapPartition("font", "FNT1"))) {      // 没有字库也能用，只是聊天时不写字
        ESP_LOGE(TAG, "Art does not match this firmware; flash the art partition again");
        lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x7A1020), 0);
        lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, 0);
        Board::GetInstance().GetBacklight()->RestoreBrightness();
        return;
    }
    if (woken && touch_) {      // 碰醒它的手指可能还没抬起来，这一下不算点了画面
        lv_indev_wait_release(touch_);
        lv_indev_read(touch_);
    }
    for (int i = 0; i < KIDS_SET_COUNT; i++) kids_ui_set(static_cast<kids_setting_t>(i), settings_[i]);
    second_at_ = lv_tick_get();
    lv_timer_create([](lv_timer_t*) { self->Tick(); }, kTickMs, nullptr);
    ready_ = true;
    ESP_LOGI(TAG, "Guoguo " GUOGUO_VERSION ", built " GUOGUO_BUILT);
    ESP_LOGI(TAG, "UI ready in %d ms. Internal RAM free %u KB (lowest %u KB), PSRAM free %u KB", static_cast<int>((esp_timer_get_time() - begin) / 1000),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
}

static bool Joining(DeviceState s) { return s == kDeviceStateStarting || s == kDeviceStateActivating; }      // 刚开机，正在连网
static bool ForAdults(DeviceState s) { return s == kDeviceStateWifiConfiguring || s == kDeviceStateActivating || s == kDeviceStateUpgrading || s == kDeviceStateAudioTesting; }

void GuoguoDisplay::Tick() {
    if (!lit_) {      // 第一次来时，第一幅画已经画好了。这时才点亮，免得看到一屏花点
        lit_ = true;
        Board::GetInstance().GetBacklight()->RestoreBrightness();
    }
    if (sensors_.PickedUp()) {
        ESP_LOGI(TAG, "Picked up");
        kids_ui_picked_up();
    }
    auto& app = Application::GetInstance();
    const DeviceState state = app.GetDeviceState();
    kids_voice_t voice = KIDS_VOICE_IDLE;
    if (state == kDeviceStateConnecting) voice = KIDS_VOICE_THINKING;
    else if (state == kDeviceStateListening) voice = heard_ ? KIDS_VOICE_THINKING : KIDS_VOICE_LISTENING;
    else if (state == kDeviceStateSpeaking) {
        heard_ = false;
        if (voice_ != KIDS_VOICE_SPEAKING && voice_ != KIDS_VOICE_HAPPY) happy_ticks_ = happy_.exchange(false) ? 900 / kTickMs : 0;
        voice = happy_ticks_ > 0 ? KIDS_VOICE_HAPPY : KIDS_VOICE_SPEAKING;
        if (happy_ticks_ > 0) happy_ticks_--;
    } else {
        heard_ = false;
    }
    // 挂断时服务器正要回答，这句回答会晚到一步。小智以为又在说话，其实没有声音，也没人来结束它
    if (state == kDeviceStateSpeaking && last_state_ == kDeviceStateIdle) EndChat();
    last_state_ = state;
    if (asked_ < 0 && state == kDeviceStateIdle) {      // 连上网了
        asked_ = 2000 / kTickMs;
        app.ToggleChatState();
    }
    if (asked_ != 0 && Joining(state)) voice = KIDS_VOICE_THINKING;
    else if (asked_ > 0 && state == kDeviceStateIdle) asked_--, voice = KIDS_VOICE_THINKING;
    else asked_ = 0;
    if (ending_ticks_ > 0) {
        ending_ticks_ = state == kDeviceStateIdle ? 0 : ending_ticks_ - 1;
        voice = KIDS_VOICE_IDLE;
    }

    // 等小伙伴说完"好呀，我们去听故事"，再打开应用并结束对话
    std::string open;
    {
        std::lock_guard<std::mutex> lock(pending_mutex_);
        if (!pending_app_.empty()) {
            const bool was_talking = voice_ == KIDS_VOICE_SPEAKING || voice_ == KIDS_VOICE_HAPPY;
            if ((was_talking && state != kDeviceStateSpeaking) || state == kDeviceStateIdle || ++pending_ticks_ > 8000 / kTickMs) open.swap(pending_app_);
        }
    }
    if (!open.empty()) {
        kids_ui_open(open.c_str());      // 先换画面再挂断，不然停着的故事会先响一声
        EndChat();                       // 晚安时间打不开，也一样要挂断
        kids_ui_voice(KIDS_VOICE_IDLE);
        voice = KIDS_VOICE_IDLE;
    }

    if (voice != voice_) {
        voice_ = voice;
        if (voice != KIDS_VOICE_IDLE) media_->StopPrompt();
        kids_ui_voice(voice);
    }
    std::string heard, says;
    {
        std::lock_guard<std::mutex> lock(pending_mutex_);
        heard.swap(heard_text_);
        says.swap(says_text_);
    }
    if (!heard.empty()) {
        understood_ = true;
        kids_ui_heard(heard.c_str());      // 不在聊天时，界面自己会忽略
    }
    if (!says.empty()) kids_ui_says(says.c_str());
    kids_ui_voice_level(voice == KIDS_VOICE_SPEAKING ? codec_->output_level() : voice == KIDS_VOICE_LISTENING ? codec_->input_level() : 0);

    const int p = progress_.exchange(-1);
    if (p >= 0 && !playing_.empty()) kids_ui_story_progress(p);
    if (ended_.exchange(false) && !playing_.empty()) {
        playing_.clear();
        kids_ui_media_ended();
    }
    if (transfer_wanted_ && (shown_files_ != transfer_->received() || shown_permille_ != transfer_->permille())) {
        shown_files_ = transfer_->received();
        shown_permille_ = transfer_->permille();
        kids_ui_received(shown_files_, shown_permille_);
    }
    if ((notice_shown_ && !ForAdults(state)) || (hotspot_shown_ && !WifiManager::GetInstance().IsConfigMode())) {
        notice_shown_ = hotspot_shown_ = expect_hotspot_ = false;
        kids_ui_notice(nullptr);
    }
    ticks_++;
    if (app.IsVoiceDetected()) voice_ticks_++;
    if (lv_tick_elaps(second_at_) >= 1000) {      // 按时钟算，不数次数：画面忙的时候两次间隔会超过 50 毫秒
        second_at_ += 1000;
        EverySecond();
    }
}

// 很小的声音不算喊它。2026-12-31 听了半小时：没人喊，它却答应了四次，最响的一下分别只有 435、339、791、201；挨着它说话有 500～2300。
// 平常喊它最响的一下要是 1200，这个数在 450～1000 之间，看是谁的声音
static constexpr int kFaint = 300;

bool GuoguoDisplay::Called() {
    if (!ready_) return false;
    const int loud = codec_->loudness();
    bool answer = loud >= kFaint;
    if (answer) {
        DisplayLockGuard lock(this);
        answer = kids_ui_called();
    }
    ESP_LOGI(TAG, "Heard its name, loudness %d: %s", loud, answer ? "answer" : "ignore");
    return answer;
}
bool GuoguoCalled() { return self->Called(); }      // 小智的主任务来问，见 tools/firmware.mjs

// 刚开机还没连上网时先记着，屏幕上是“等我一下……”，一连上就开始听。等不到的话，见 ReportStatus
void GuoguoDisplay::Talk() {
    auto& app = Application::GetInstance();
    media_->StopPrompt();
    if (Joining(app.GetDeviceState())) asked_ = -1;
    else app.ToggleChatState();
}

// 小智没有现成的“挂断”：说话时要先打断，回到听的状态才能挂。正在连接时它会占着主任务，等连上了再挂
void GuoguoDisplay::EndChat() {
    auto& app = Application::GetInstance();
    voice_ = KIDS_VOICE_IDLE;
    asked_ = 0;
    const DeviceState now = app.GetDeviceState();
    if (ending_ticks_ > 0 || now == kDeviceStateIdle || Joining(now)) return;
    ending_ticks_ = 15 * 1000 / kTickMs;
    app.Schedule([] {
        auto& app = Application::GetInstance();
        const DeviceState state = app.GetDeviceState();
        if (state == kDeviceStateConnecting) {
            app.SetDeviceState(kDeviceStateIdle);
            return;
        }
        if (state == kDeviceStateSpeaking) {
            app.AbortSpeaking(kAbortReasonNone);
            app.GetAudioService().ResetDecoder();      // 还没放完的也不放了
            app.SetDeviceState(kDeviceStateListening);
        }
        if (app.GetDeviceState() == kDeviceStateListening) app.WakeWordInvoke("");      // 正在听的时候，它的意思是挂断
    });
}

// 小智要等服务器说再见才算聊完。旁边一直有人说话就一直不挂，说的话都会传到服务器。所以一会儿没对上话，就自己挂断
void GuoguoDisplay::WatchChat(bool someone_speaking) {
    const bool understood = std::exchange(understood_, false);
    if (voice_ == KIDS_VOICE_IDLE) {
        watch_ = {};
        return;
    }
    static constexpr int kLong = 5 * 60;
    const bool speaking = voice_ == KIDS_VOICE_SPEAKING || voice_ == KIDS_VOICE_HAPPY;
    const bool app_waits = voice_ == KIDS_VOICE_LISTENING && strcmp(kids_ui_current(), "home") != 0;                           // 应用停着等它聊完
    const bool forgotten = watch_.seconds >= kLong && lv_display_get_inactive_time(lv_display_) >= kLong * 1000;      // 聊了很久，一直没人碰过屏幕
    if (!watch_.GiveUp(understood || speaking || last_state_ == kDeviceStateConnecting, someone_speaking, app_waits || forgotten)) return;
    ESP_LOGI(TAG, "Hang up after %d s, no exchange for %d s", watch_.seconds, watch_.waiting);
    EndChat();
    kids_ui_voice(KIDS_VOICE_IDLE);
}

void GuoguoDisplay::EverySecond() {
    const DeviceState state = Application::GetInstance().GetDeviceState();
    const bool chatting = state == kDeviceStateListening || state == kDeviceStateSpeaking;
    WatchChat(voice_ticks_ >= 3);
    if (++seconds_ % 10 == 0 || chatting) {      // 它自己说话时，“有人说话”应该接近 0，不然就是听见了自己
        const int mic = codec_->TakeMicPeak(), ref = codec_->TakeRefPeak(), pauses = codec_->TakePauses();
        if (codec_->input_enabled()) ESP_LOGI(TAG, "%s: mic peak %d, speaker loopback peak %d, human voice %d%%, paused %d times", !chatting ? "Waiting" : state == kDeviceStateListening ? "Listening" : "Speaking", mic, ref, chatting ? voice_ticks_ * 100 / ticks_ : 0, pauses);
        ticks_ = voice_ticks_ = 0;
    }
    if (seconds_ % 60 == 0) ESP_LOGI(TAG, "PSRAM free %u KB (lowest %u KB). %s. %s", static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024), static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024), crashes_.c_str(), sensors_.nap().c_str());

    sensors_.EverySecond();
    const time_t now = time(nullptr);
    struct tm t = {};
    localtime_r(&now, &t);
    const bool clock_ok = t.tm_year >= 125;      // 联网对过时，或者时钟芯片一直走着
    CountTime(clock_ok, t);
    ReportStatus(clock_ok, t);
    WatchHotspot();

    // 转盘会连着变很多次，停下来再一起存，免得反复写 Flash
    for (int i = 0; i < KIDS_SET_COUNT; i++) {
        if (!(unsaved_ >> i & 1)) continue;
        if (kSettingKeys[i]) SaveInt(kSettingKeys[i], settings_[i]);
        else Application::GetInstance().Schedule([value = settings_[i]] { Settings("display", true).SetInt("brightness", value); });
    }
    unsaved_ = 0;

    if (transfer_wanted_ || state == kDeviceStateUpgrading) kids_ui_in_use();
    if (transfer_wanted_ && transfer_->running() && transfer_->idle_seconds() > 10 * 60) kids_ui_open("home");      // 忘了退出
    if (MayPowerDown() && on_power_down) on_power_down();
}

bool GuoguoDisplay::MayPowerDown() const {
    const DeviceState s = Application::GetInstance().GetDeviceState();
    const bool busy = transfer_wanted_ || s == kDeviceStateUpgrading || s == kDeviceStateConnecting || s == kDeviceStateListening || s == kDeviceStateSpeaking;
    return rest_ == KIDS_OFF && sensors_.on_battery() && !busy;
}

void GuoguoDisplay::CountTime(bool clock_ok, const struct tm& t) {
    const int today = Nap::Day(t);
    if (clock_ok && (today != used_day_ || !day_known_)) {
        // 刚知道日期：还是上次那天，就把之前玩的加回来；已经是新的一天，这次开机玩的照样算今天的
        if (today == used_day_) used_seconds_ += owed_seconds_;
        else if (day_known_) used_seconds_ = 0;
        used_day_ = today;
        day_known_ = true;
        owed_seconds_ = 0;
        SaveInt("day", today);
        SaveInt("used", used_seconds_);
    }
    const bool adult = strcmp(kids_ui_current(), "parent") == 0;
    const bool active = !adult && (kids_ui_playing() || voice_ != KIDS_VOICE_IDLE || lv_display_get_inactive_time(lv_display_) < 60 * 1000);
    if (active && ++used_seconds_ % 300 == 0 && day_known_) SaveInt("used", used_seconds_);
    if (voice_ != KIDS_VOICE_IDLE) return;      // 话说到一半不打断
    kids_ui_time_up(used_seconds_ >= settings_[KIDS_SET_MINUTES] * 60);
    if (clock_ok) kids_ui_bedtime(Nap::Night(t, settings_[KIDS_SET_BEDTIME]));
}

void GuoguoDisplay::ReportStatus(bool clock_ok, const struct tm& t) {
    auto& wifi = WifiManager::GetInstance();
    kids_status_t st = {};
    st.battery = sensors_.battery();
    st.charging = sensors_.charging();
    st.minute = clock_ok ? t.tm_hour * 60 + t.tm_min : -1;
    if (wifi.IsConnected()) {
        const int rssi = wifi.GetRssi();
        st.signal = rssi >= -62 ? 3 : rssi >= -74 ? 2 : 1;
        strlcpy(st.ssid, wifi.GetSsid().c_str(), sizeof(st.ssid));
    }
    // 连着 Wi-Fi 但还没和服务器说上话，也不能聊天，孩子点小伙伴时要告诉他。
    // 存过 Wi-Fi 的话，刚开机的 20 秒先不说，多半马上就能连上：这时点它，会请孩子等一下
    const DeviceState state = Application::GetInstance().GetDeviceState();
    const bool soon = Joining(state) && esp_timer_get_time() < 20 * 1000000 && !SsidManager::GetInstance().GetSsidList().empty();
    kids_ui_offline(!soon && (st.signal == 0 || state == kDeviceStateStarting || ForAdults(state)));
    kids_ui_status(&st);
}

void GuoguoDisplay::ChangeSetting(kids_setting_t id, int value) {
    settings_[id] = value;
    unsaved_ |= 1u << id;
    if (id == KIDS_SET_VOLUME) Application::GetInstance().Schedule([value] {
        self->codec_->SetMaxVolume(value);
        self->codec_->SetOutputVolume(value);
    });
    else if (id == KIDS_SET_BRIGHT) Board::GetInstance().GetBacklight()->SetBrightness(static_cast<uint8_t>(value));
}

// 在主任务里做：开关网页服务、重新看卡上有什么，都不能卡住界面
void GuoguoDisplay::SwitchTransfer(bool on) {
    auto& board = Board::GetInstance();
    if (on) {
        const bool ok = transfer_->Start();
        if (ok) board.SetPowerSaveLevel(PowerSaveLevel::PERFORMANCE);
        const std::string address = WifiManager::GetInstance().GetIpAddress();
        DisplayLockGuard lock(this);
        shown_files_ = 0;
        shown_permille_ = -1;
        kids_ui_transfer(ok ? address.c_str() : nullptr, content_->card() ? transfer_->code() : nullptr);
        return;
    }
    if (!transfer_->running()) return;
    transfer_->Stop();
    board.SetPowerSaveLevel(PowerSaveLevel::LOW_POWER);
    if (!transfer_->changed()) return;
    auto files = content_->Scan();
    DisplayLockGuard lock(this);
    content_->Use(std::move(files));
}

// 也在主任务里做：看存储卡还剩多少，可能要等一会儿
void GuoguoDisplay::ReportAbout() {
    uint64_t total = 0, free = 0;
    const bool card = content_->card() && esp_vfs_fat_info(Content::kRoot, &total, &free) == ESP_OK;
    auto& wifi = WifiManager::GetInstance();
    const std::string address = wifi.IsConnected() ? wifi.GetIpAddress() : "";
    const kids_about_t info = {.built = GUOGUO_BUILT, .xiaozhi = esp_app_get_description()->version, .address = address.c_str(), .card_mb = card ? static_cast<int>(free >> 20) : -1, .quiet = GUOGUO_QUIET};
    DisplayLockGuard lock(this);
    kids_ui_about(&info);
}

void GuoguoDisplay::ExpectHotspot() {
    expect_hotspot_ = true;
    auto& wifi = WifiManager::GetInstance();
    if (!ready_ || !wifi.IsConfigMode()) return;
    DisplayLockGuard lock(this);      // 热点早就开着，马上显示
    hotspot_shown_ = true;
    kids_ui_hotspot(wifi.GetApSsid().c_str());
}

void GuoguoDisplay::CloseHotspot() {
    expect_hotspot_ = false;
    if (!SsidManager::GetInstance().GetSsidList().empty()) Application::GetInstance().Schedule([] { WifiManager::GetInstance().StopConfigAp(); });      // 会自己连回去
}

// 大人开了热点又走开了：三分钟没有手机连上来就收起来，不然玩具一直没有网
void GuoguoDisplay::WatchHotspot() {
    wifi_sta_list_t phones = {};
    const bool open = WifiManager::GetInstance().IsConfigMode(), used = open && esp_wifi_ap_get_sta_list(&phones) == ESP_OK && phones.num > 0;
    if (used) kids_ui_in_use();
    if (!open || used) hotspot_seconds_ = 0;
    else if (++hotspot_seconds_ == 180) CloseHotspot();
}

void GuoguoDisplay::BeforeNap(Nap& nap) {
    nap.bedtime = settings_[KIDS_SET_BEDTIME];
    nap.full_day = -1;
    if (!day_known_) return;
    if (used_seconds_ >= settings_[KIDS_SET_MINUTES] * 60) nap.full_day = used_day_;
    Settings s("guoguo", true);
    s.SetInt("used", used_seconds_);
    s.SetInt("day", used_day_);
}

void GuoguoDisplay::SaveInt(const char* key, int value) {
    Application::GetInstance().Schedule([key, value] {
        Settings s("guoguo", true);
        s.SetInt(key, value);
    });
}

void GuoguoDisplay::OpenAfterTalking(const std::string& app) {
    std::lock_guard<std::mutex> lock(pending_mutex_);
    pending_app_ = app;
    pending_ticks_ = 0;
}

bool GuoguoDisplay::SetFriend(const std::string& theme) {
    if (!ready_) return false;
    DisplayLockGuard lock(this);
    return kids_ui_theme(theme.c_str());
}

void GuoguoDisplay::GoHome() {
    if (!ready_) return;
    DisplayLockGuard lock(this);
    kids_ui_open("home");
}

bool GuoguoDisplay::SetEmotion(const char* emotion) {
    static constexpr const char* kHappy[] = {"happy", "laughing", "funny", "loving", "delicious", "kissy", "winking", "silly", "cool"};
    for (const char* e : kHappy) if (emotion && strcmp(emotion, e) == 0) happy_ = true;
    return true;
}

static std::string SixDigits(const char* s) {
    std::string run;
    for (;; s++) {
        if (*s >= '0' && *s <= '9') { run += *s; continue; }
        if (run.size() == 6) return run;
        run.clear();
        if (!*s) return run;
    }
}

void GuoguoDisplay::SetChatMessage(const char* role, const char* content) {
    if (!content || !content[0]) return;
    const bool user = strcmp(role, "user") == 0;
    if (user || strcmp(role, "assistant") == 0) {      // 小伙伴听到的、正在说的。界面任务来取，见 Tick
        std::lock_guard<std::mutex> lock(pending_mutex_);
        (user ? heard_text_ : says_text_) = content;
        if (user) heard_ = true;                       // 听懂了，正在想怎么回答
        return;
    }
    const DeviceState state = Application::GetInstance().GetDeviceState();
    if (!ready_ || !ForAdults(state)) return;
    if (state == kDeviceStateWifiConfiguring) {
        // 存过 Wi-Fi 又没人要换，就不该有热点：多半是大人点了“换一个 Wi-Fi”马上又退出了
        if (expect_hotspot_ || SsidManager::GetInstance().GetSsidList().empty()) ExpectHotspot();
        else CloseHotspot();
        return;
    }
    const std::string code = SixDigits(content);
    if (state == kDeviceStateActivating && code.empty()) return;      // 服务器连不上之类的事不弹出来，设置的“网络”页里看得到
    DisplayLockGuard lock(this);
    notice_shown_ = true;
    if (state == kDeviceStateUpgrading && strcmp(kids_ui_current(), "home") != 0) kids_ui_open("home");      // 升级完会重启，先停下手里的游戏
    if (code.empty()) kids_ui_notice(content);
    else kids_ui_activation(code.c_str());      // 服务器给的是一整句话，只取数字
}

void GuoguoDisplay::ClearChatMessages() { heard_ = false; }
