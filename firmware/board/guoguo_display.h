// 果果界面和小智之间的桥。小智以为这是一块普通屏幕，实际上由 ui/ 里的界面接管。
#pragma once
#include "device_state.h"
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
struct Nap;
class Transfer;

// 什么时候该自己挂断，每秒问一次。只看多久没有对答，因为房间里有人聊天、放电视时，人声检测几乎一直有反应
struct ChatWatch {
    int seconds = 0, waiting = 0, silent = 0;      // 聊了几秒；几秒没有对答；几秒没人出声

    // busy：正在连接、刚听懂一句，或者它正在说。hurry：别等太久，但有人正说着就再等等
    bool GiveUp(bool busy, bool someone_speaking, bool hurry) {
        seconds++;
        waiting = busy ? 0 : waiting + 1;
        silent = someone_speaking ? 0 : silent + 1;
        return waiting >= 30 || (hurry && waiting >= 10 && silent >= 2);
    }
};

class GuoguoDisplay : public Display {
public:
    GuoguoDisplay(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch, Sensors& sensors);

    std::function<void()> on_wifi_setup;     // 家长要换 Wi-Fi，请打开玩具的热点
    std::function<void()> on_power_down;     // 没人玩，可以断电了

    // 孩子在对话里要求打开应用。先让小伙伴把话说完，再切过去并结束对话。
    void OpenAfterTalking(const std::string& app);
    bool SetFriend(const std::string& theme);
    void GoHome();
    void ExpectHotspot();                    // 接下来热点打开时，要在屏幕上告诉大人怎么连
    bool Called();                           // 听见像是有人喊“你好小智”，要不要理
    bool MayPowerDown() const;               // 屏幕因为没人玩关着，又只靠电池，也没在忙别的
    void BeforeNap(Nap& nap);                // 断电前：今天玩了多久存好，什么时候拿起来不该醒记好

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
    void Talk();               // 孩子点了小伙伴
    void EndChat();            // 不聊了，马上挂断。在界面任务里调用
    void WatchChat(bool someone_speaking);      // 聊完了没人挂断，就自己挂断
    void CountTime(bool clock_ok, const struct tm& now);
    void ReportStatus(bool clock_ok, const struct tm& now);
    void ChangeSetting(kids_setting_t id, int value);
    void SaveInt(const char* key, int value);
    void SwitchTransfer(bool on);
    void ReportAbout();        // 家长打开了“关于”
    void WatchHotspot();
    void CloseHotspot();       // 收起热点，接着连存过的 Wi-Fi
    void Play(const std::string& path, kids_cmd_t cmd);
    kids_host_t MakeHost();

    lv_display_t* lv_display_ = nullptr;
    lv_indev_t* touch_ = nullptr;
    bool ready_ = false, lit_ = false;
    kids_rest_t rest_ = KIDS_AWAKE;
    GuoguoCodec* codec_ = nullptr;
    std::unique_ptr<Content> content_;
    std::unique_ptr<MediaPlayer> media_;
    std::unique_ptr<Transfer> transfer_;
    Sensors& sensors_;

    std::atomic<bool> heard_{false}, happy_{false}, ended_{false}, notice_shown_{false}, expect_hotspot_{false}, hotspot_shown_{false};
    std::atomic<int> progress_{-1};
    kids_voice_t voice_ = KIDS_VOICE_IDLE;
    DeviceState last_state_ = kDeviceStateUnknown;
    int ending_ticks_ = 0;     // 正在挂断，小智的状态还没跟上。最多等这么久
    int asked_ = 0;            // 孩子想聊天，可是刚开机还没连上网：-1 在等；连上后请小智开始听，它跟上之前最多再等这么久
    ChatWatch watch_;
    bool understood_ = false;  // 这一秒里听懂了一句
    int happy_ticks_ = 0, ticks_ = 0, voice_ticks_ = 0, seconds_ = 0;
    std::string playing_;      // 正在讲的故事，没有就是空的
    uint32_t second_at_ = 0;
    std::string crashes_;      // 出错重启过几次，写日志用
    std::mutex pending_mutex_;                  // 保护下面三个，小智的任务写，界面任务取
    std::string pending_app_, heard_text_, says_text_;
    int pending_ticks_ = 0;
    int settings_[KIDS_SET_COUNT] = {60, 40, 20 * 60 + 30, 0, 75, 1};
    uint32_t unsaved_ = 0;      // 哪几项设置还没存进 Flash
    int hotspot_seconds_ = 0;   // 热点开了多久没有手机连上来
    bool transfer_wanted_ = false;
    int shown_files_ = 0, shown_permille_ = -1;

    int used_seconds_ = 0, used_day_ = -1;
    bool day_known_ = true;     // 开机时知不知道今天是哪天
    int owed_seconds_ = 0;      // 不知道日期时，上次存下的时长先放在这里
};
