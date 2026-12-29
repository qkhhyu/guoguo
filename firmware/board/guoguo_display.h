// 果果界面和小智之间的桥。小智以为这是一块普通屏幕，实际上由 ui/ 里的界面接管。
#pragma once
#include "display/display.h"
#include "kids_ui.h"

#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_touch.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

class Content;
class GuoguoCodec;
class MediaPlayer;

class GuoguoDisplay : public Display {
public:
    GuoguoDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch);

    std::function<void()> on_touch;      // 有人碰屏幕，用来唤醒背光

    // 孩子在对话里要求打开应用。先让小伙伴把话说完，再切过去并结束对话。
    void OpenAfterTalking(const std::string& app);
    bool SetFriend(const std::string& theme);
    void GoHome();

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
    bool MapArt();
    void Tick();               // 每 50 毫秒：把小智的状态翻译成小伙伴的表情
    void EverySecond();        // 断网、晚安时间、每天玩多久
    void SaveInt(const char* key, int value);
    kids_host_t MakeHost();

    lv_display_t* lv_display_ = nullptr;
    const void* art_ = nullptr;
    bool ready_ = false;
    GuoguoCodec* codec_ = nullptr;
    std::unique_ptr<Content> content_;
    std::unique_ptr<MediaPlayer> media_;

    std::atomic<bool> heard_{false}, happy_{false}, ended_{false}, notice_shown_{false};
    std::atomic<int> progress_{-1};
    kids_voice_t voice_ = KIDS_VOICE_IDLE;
    int happy_ticks_ = 0, ticks_ = 0, voice_ticks_ = 0, seconds_ = 0, playing_story_ = -1;
    uint32_t second_at_ = 0;
    std::mutex pending_mutex_;
    std::string pending_app_;
    int pending_ticks_ = 0;
    int settings_[KIDS_SET_COUNT] = {60, 40, 20 * 60 + 30, 0};
    int used_seconds_ = 0, used_day_ = -1;
};
