#include "guoguo_display.h"
#include "application.h"
#include "board.h"
#include "config.h"
#include "content.h"
#include "guoguo_codec.h"
#include "media_player.h"
#include "settings.h"

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <esp_partition.h>
#include <esp_random.h>
#include <wifi_manager.h>

#include <cstring>
#include <ctime>

#define TAG "GuoguoDisplay"

LV_FONT_DECLARE(BUILTIN_TEXT_FONT);

static constexpr int kTickMs = 50;
static constexpr const char* kSettingKeys[KIDS_SET_COUNT] = {"volume", "minutes", "bedtime", "friend"};
static GuoguoDisplay* self;      // 界面的回调是 C 函数，靠它找到对象

GuoguoDisplay::GuoguoDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch) {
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
        lv_indev_t* indev = lvgl_port_add_touch(&tc);
        if (indev) {
            lv_indev_add_event_cb(indev, [](lv_event_t*) { if (self->on_touch) self->on_touch(); }, LV_EVENT_PRESSED, nullptr);
        }
    }
}

bool GuoguoDisplay::Lock(int timeout_ms) { return lvgl_port_lock(timeout_ms); }
void GuoguoDisplay::Unlock() { lvgl_port_unlock(); }

// 图包直接从 Flash 映射，不占内存
bool GuoguoDisplay::MapArt() {
    const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "art");
    struct { char magic[4]; uint32_t count; } head = {};
    if (!part || esp_partition_read(part, 0, &head, sizeof(head)) != ESP_OK || memcmp(head.magic, "ART1", 4) != 0 || head.count == 0 || head.count > 1000) {
        ESP_LOGE(TAG, "The art partition is missing or empty");
        return false;
    }
    uint32_t last[4] = {};      // 最后一张图的登记项，用来算出实际大小
    esp_partition_read(part, 8 + (head.count - 1) * 16, last, sizeof(last));
    const uint32_t bytes = (last[2] + last[3] + 0xffff) & ~0xffffu;
    if (bytes > part->size) return false;
    esp_partition_mmap_handle_t handle;
    const esp_err_t err = esp_partition_mmap(part, 0, bytes, ESP_PARTITION_MMAP_DATA, &art_, &handle);
    ESP_LOGI(TAG, "Art: %u images, %u KB mapped, %s", static_cast<unsigned>(head.count), static_cast<unsigned>(bytes / 1024), esp_err_to_name(err));
    return err == ESP_OK;
}

kids_host_t GuoguoDisplay::MakeHost() {
    kids_host_t h = {};
    h.say = [](const char* text) {
        if (text[0] && self->voice_ == KIDS_VOICE_IDLE) self->media_->Say(text);
    };
    h.sfx = [](kids_sfx_t id) {
        static constexpr int kTone[][3] = {{520, 760, 70}, {300, 460, 90}, {420, 1300, 80}, {880, 1320, 160}, {520, 1050, 420}, {180, 90, 260}, {1500, 700, 50}};
        self->media_->Beep(kTone[id][0], kTone[id][1], kTone[id][2]);
    };
    h.talk = [] {
        self->media_->StopPrompt();
        Application::GetInstance().ToggleChatState();
    };
    h.count = [](kids_media_t k) { return k == KIDS_STORY ? self->content_->stories() : k == KIDS_PHOTO ? self->content_->photos() : 0; };
    h.title = [](kids_media_t k, int i) -> const char* {
        static std::string title;
        title = k == KIDS_STORY ? Content::Title(self->content_->story(i)) : k == KIDS_PHOTO ? Content::Title(self->content_->photo(i)) : "";
        return title.c_str();
    };
    h.cover = [](kids_media_t k, int i) -> const lv_image_dsc_t* {
        std::string path = k == KIDS_STORY ? self->content_->story(i) : self->content_->photo(i);
        if (k == KIDS_STORY) path = path.substr(0, path.rfind('.')) + ".jpg";
        const lv_image_dsc_t* img = self->content_->Image(path);
        return img ? img : kids_ui_blank_cover();
    };
    h.media = [](kids_media_t k, int i, kids_cmd_t cmd) {
        if (k != KIDS_STORY) return;
        if (cmd == KIDS_PLAY) {
            if (self->playing_story_ == i) {
                self->media_->ResumeStory();
            } else {
                self->playing_story_ = i;
                self->media_->PlayStory(self->content_->story(i));
            }
        } else if (cmd == KIDS_PAUSE) {
            self->media_->PauseStory();
        } else {
            self->playing_story_ = -1;
            self->media_->StopStory();
        }
    };
    h.show_view = [](lv_obj_t*, int) {};
    h.setting = [](kids_setting_t id, int value) {
        self->settings_[id] = value;
        if (id == KIDS_SET_VOLUME) Application::GetInstance().Schedule([value] { self->codec_->SetMaxVolume(value); });
        self->SaveInt(kSettingKeys[id], value);
    };
    return h;
}

void GuoguoDisplay::SetupUI() {
    Display::SetupUI();
    if (!lv_display_) return;
    codec_ = static_cast<GuoguoCodec*>(Board::GetInstance().GetAudioCodec());
    content_ = std::make_unique<Content>();
    if (content_->Mount()) content_->Scan();
    media_ = std::make_unique<MediaPlayer>(codec_);
    media_->on_progress = [this](int p) { progress_ = p; };
    media_->on_ended = [this] { ended_ = true; };
    {
        Settings s("guoguo", false);
        for (int i = 0; i < KIDS_SET_COUNT; i++) settings_[i] = s.GetInt(kSettingKeys[i], settings_[i]);
        used_seconds_ = s.GetInt("used", 0);
        used_day_ = s.GetInt("day", -1);
    }
    codec_->SetMaxVolume(settings_[KIDS_SET_VOLUME]);

    DisplayLockGuard lock(this);
    lv_display_set_theme(lv_display_, nullptr);
    static kids_host_t host;
    host = MakeHost();
    lv_rand_set_seed(esp_random());
    if (!MapArt() || !kids_ui_init(&host, art_)) {
        ESP_LOGE(TAG, "Art does not match this firmware; flash the art partition again");
        lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x7A1020), 0);
        lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, 0);
        return;
    }
    for (int i = 0; i < KIDS_SET_COUNT; i++) kids_ui_set(static_cast<kids_setting_t>(i), settings_[i]);
    second_at_ = lv_tick_get();
    lv_timer_create([](lv_timer_t*) { self->Tick(); }, kTickMs, nullptr);
    ready_ = true;
    ESP_LOGI(TAG, "UI ready. Internal RAM free %u KB (lowest %u KB), PSRAM free %u KB",
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
}

static bool ForAdults(DeviceState s) { return s == kDeviceStateWifiConfiguring || s == kDeviceStateActivating || s == kDeviceStateUpgrading || s == kDeviceStateAudioTesting; }

void GuoguoDisplay::Tick() {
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
        voice = KIDS_VOICE_IDLE;
        if (state == kDeviceStateListening || state == kDeviceStateSpeaking) app.ToggleChatState();
    }

    if (voice != voice_) {
        voice_ = voice;
        if (voice != KIDS_VOICE_IDLE) media_->StopPrompt();
        kids_ui_voice(voice);
    }
    if (!open.empty()) kids_ui_open(open.c_str());
    kids_ui_voice_level(voice == KIDS_VOICE_SPEAKING ? codec_->output_level() : voice == KIDS_VOICE_LISTENING ? codec_->input_level() : 0);

    const int p = progress_.exchange(-1);
    if (p >= 0 && playing_story_ >= 0) kids_ui_story_progress(p);
    if (ended_.exchange(false) && playing_story_ >= 0) {
        playing_story_ = -1;
        kids_ui_media_ended();
    }
    if (notice_shown_ && !ForAdults(state)) {
        notice_shown_ = false;
        kids_ui_notice(nullptr, nullptr);
    }
    ticks_++;
    if (app.IsVoiceDetected()) voice_ticks_++;
    if (lv_tick_elaps(second_at_) >= 1000) {      // 按时钟算，不数次数：画面忙的时候两次间隔会超过 50 毫秒
        second_at_ += 1000;
        EverySecond();
    }
}

void GuoguoDisplay::EverySecond() {
    const bool listening = Application::GetInstance().GetDeviceState() == kDeviceStateListening;
    if (++seconds_ % 10 == 0 || listening) {
        const int mic = codec_->TakeMicPeak(), ref = codec_->TakeRefPeak();
        if (codec_->input_enabled()) ESP_LOGI(TAG, "%s: mic peak %d, speaker loopback peak %d, human voice %d%%", listening ? "Listening" : "Waiting", mic, ref, voice_ticks_ * 100 / ticks_);
        ticks_ = voice_ticks_ = 0;
    }
    kids_ui_offline(!WifiManager::GetInstance().IsConnected());

    const time_t now = time(nullptr);
    struct tm t = {};
    localtime_r(&now, &t);
    const bool clock_ok = t.tm_year >= 125;      // 联网对过时之后才可信
    const int today = clock_ok ? t.tm_year * 366 + t.tm_yday : used_day_;
    if (today != used_day_) {
        used_day_ = today;
        used_seconds_ = 0;
        SaveInt("day", today);
        SaveInt("used", 0);
    }
    const bool active = media_->story_playing() || voice_ != KIDS_VOICE_IDLE || lv_display_get_inactive_time(lv_display_) < 60 * 1000;
    if (active && ++used_seconds_ % 300 == 0) SaveInt("used", used_seconds_);
    if (voice_ != KIDS_VOICE_IDLE) return;      // 话说到一半不打断
    kids_ui_time_up(used_seconds_ >= settings_[KIDS_SET_MINUTES] * 60);
    if (clock_ok) {
        const int minute = t.tm_hour * 60 + t.tm_min;
        kids_ui_bedtime(minute >= settings_[KIDS_SET_BEDTIME] || minute < 6 * 60);
    }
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
    if (strcmp(role, "user") == 0) heard_ = true;      // 听懂了，正在想怎么回答
    if (!ready_ || strcmp(role, "system") != 0 || !ForAdults(Application::GetInstance().GetDeviceState())) return;
    DisplayLockGuard lock(this);
    notice_shown_ = true;
    if (Application::GetInstance().GetDeviceState() == kDeviceStateUpgrading && strcmp(kids_ui_current(), "home") != 0) kids_ui_open("home");      // 升级完会重启，先停下手里的游戏
    const std::string code = SixDigits(content);
    if (code.empty()) kids_ui_notice(content, &BUILTIN_TEXT_FONT);
    else kids_ui_activation(code.c_str());      // 服务器给的整句话里有内置字体没有的字，只取数字
}

void GuoguoDisplay::ClearChatMessages() { heard_ = false; }
