// 果果界面和小智之间的桥。小智以为这是一块普通屏幕，实际上由 ui/ 里的界面接管。
#pragma once
#include "display/display.h"
#include "kids_ui.h"

#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_touch.h>

#include <atomic>
#include <ctime>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

class Content;
class GuoguoCodec;
class MediaPlayer;
class Sensors;
class Transfer;

class GuoguoDisplay : public Display {
public:
    GuoguoDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch, Sensors& sensors);

    std::function<void()> on_touch;          // 有人碰屏幕，用来唤醒背光
    std::function<void()> on_wifi_setup;     // 家长要换 Wi-Fi，请打开玩具的热点

    // 孩子在对话里要求打开应用。先让小伙伴把话说完，再切过去并结束对话。
    void OpenAfterTalking(const std::string& app);
    bool SetFriend(const std::string& theme);
    void GoHome();
    void ExpectHotspot();                    // 接下来热点打开时，要在屏幕上告诉大人怎么连

    // 小智调用的接口
    void SetupUI() override;
    void SetStatus(const char*) override {}
    void ShowNotification(const char*, int) override {}
    void ShowNotification(const std::string&, int) override {}
    bool SetEmotion(const char* emotion) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;
    void UpdateStatusBar(bool) override {}
    void SetPowerSaveMode(bool) override {}

private:
    bool Lock(int timeout_ms) override;
    void Unlock() override;
    void Tick();               // 每 50 毫秒：把小智的状态翻译成小伙伴的表情
    void EverySecond();        // 断网、晚安时间、每天玩多久、电量
    void CountTime(bool clock_ok, const struct tm& now);
    void ReportStatus(bool clock_ok, const struct tm& now);
    void ChangeSetting(kids_setting_t id, int value);
    void SaveInt(const char* key, int value);
    void SwitchTransfer(bool on);
    void WatchHotspot();
    void CloseHotspot();       // 收起热点，接着连存过的 Wi-Fi
    void Play(const std::string& path, kids_cmd_t cmd);
    kids_host_t MakeHost();

    lv_display_t* lv_display_ = nullptr;
    bool ready_ = false;
    GuoguoCodec* codec_ = nullptr;
    std::unique_ptr<Content> content_;
    std::unique_ptr<MediaPlayer> media_;
    std::unique_ptr<Transfer> transfer_;
    Sensors& sensors_;

    std::atomic<bool> heard_{false}, happy_{false}, ended_{false}, notice_shown_{false}, expect_hotspot_{false}, hotspot_shown_{false};
    std::atomic<int> progress_{-1};
    kids_voice_t voice_ = KIDS_VOICE_IDLE;
    int happy_ticks_ = 0, ticks_ = 0, voice_ticks_ = 0, seconds_ = 0;
    std::string playing_;      // 正在讲的故事，没有就是空的
    uint32_t second_at_ = 0;
    std::mutex pending_mutex_;
    std::string pending_app_;
    int pending_ticks_ = 0;
    int settings_[KIDS_SET_COUNT] = {60, 40, 20 * 60 + 30, 0, 75};
    uint32_t unsaved_ = 0;      // 哪几项设置还没存进 Flash
    int hotspot_seconds_ = 0;   // 热点开了多久没有手机连上来
    bool transfer_wanted_ = false;
    int shown_files_ = 0, shown_permille_ = -1;

    int used_seconds_ = 0, used_day_ = -1;
    bool day_known_ = true;     // 开机时知不知道今天是哪天
    int owed_seconds_ = 0;      // 不知道日期时，上次存下的时长先放在这里
};
