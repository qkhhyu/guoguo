// 本地声音：SD 卡里的故事，以及界面要念的短句和提示音。
// 一个后台任务负责读卡、解码和播放。故事被打断后记得位置，可以接着讲。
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
    void PlayStory(const std::string& path);
    void PauseStory();
    void ResumeStory();
    void StopStory();
    void Say(const std::string& text);      // 播放预先录好的句子，找不到录音就只打印日志
    void Beep(int from_hz, int to_hz, int ms);
    void StopPrompt();

    bool story_playing() const { return story_playing_; }

    // 在播放任务里调用
    std::function<void(int permille)> on_progress;
    std::function<void()> on_ended;

    static std::string PromptPath(const std::string& text);      // 句子对应的录音文件，不含扩展名

private:
    enum class Cmd : uint8_t { kPlayStory, kPauseStory, kResumeStory, kStopStory, kSay, kBeep, kStopPrompt };
    struct Message {
        Cmd cmd;
        int a, b, c;
        char* text;      // 由接收方释放
    };
    void Send(Cmd cmd, const std::string* text = nullptr, int a = 0, int b = 0, int c = 0);
    void Run();
    void Handle(const Message& m);
    void PlayTone(int from_hz, int to_hz, int ms);

    GuoguoCodec* codec_;
    QueueHandle_t queue_;
    std::unique_ptr<Track> story_, prompt_;
    std::atomic<bool> story_playing_{false};
};
