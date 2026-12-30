// 本地声音：存储卡里的故事、Flash 里自带的故事和界面短句，还有提示音。
// 一个后台任务负责读取、解码和播放。故事被打断后记得位置，可以接着讲。
#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include <atomic>
#include <functional>
#include <memory>
#include <string>

class GuoguoCodec;
class Track;

class MediaPlayer {
public:
    explicit MediaPlayer(GuoguoCodec* codec);
    ~MediaPlayer();

    // 以下函数都立即返回，可在任何任务里调用
    void PlayStory(const std::string& path);      // 存储卡上的文件，或者 ClipPath() 给出的自带录音
    void PauseStory();
    void ResumeStory();
    void StopStory();
    void Say(const std::string& text);      // 播放录好的句子：先找存储卡，再找 Flash。都没有就只打印日志
    void Announce(const std::string& title, const std::string& story);      // 念故事的名字。没有录音就放几秒开头，让孩子听出来是哪个
    void Beep(int from_hz, int to_hz, int ms);
    void Note(int hz);      // 像八音盒那样叮一声。正在念的话先停下，上一声没散完也不等
    void StopPrompt();

    bool story_playing() const { return story_playing_; }

    // 在播放任务里调用
    std::function<void(int permille)> on_progress;
    std::function<void()> on_ended;

    static uint32_t Hash(const std::string& text);                   // 每句话的录音都用它的哈希起名
    static std::string ClipPath(const std::string& text);            // Flash 里这句话的录音

private:
    enum class Cmd : uint8_t { kPlayStory, kPauseStory, kResumeStory, kStopStory, kSay, kAnnounce, kBeep, kNote, kStopPrompt };
    struct Message {
        Cmd cmd;
        int a, b, c;
        char* text;      // 由接收方释放
    };
    void Send(Cmd cmd, const std::string* text = nullptr, int a = 0, int b = 0, int c = 0);
    void Run();
    void Handle(const Message& m);
    bool OpenPrompt(const std::string& text);
    void PlayTone(int from_hz, int to_hz, int ms, bool bell = false);

    GuoguoCodec* codec_;
    QueueHandle_t queue_;
    const uint8_t* voice_;      // 语音包
    std::unique_ptr<Track> story_, prompt_;
    bool fresh_ = true;         // 接下来放的和前面不是同一段
    int prompt_left_ = 0;       // 还能放多少个采样，用来只放故事的开头；0 表示不限
    std::atomic<bool> story_playing_{false};
};
