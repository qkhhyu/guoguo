// 声音出口。小智说话和本地故事共用一个喇叭，都从这里走。
#pragma once
#include "codecs/box_audio_codec.h"
#include "config.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>

class GuoguoCodec : public BoxAudioCodec {
public:
    using BoxAudioCodec::BoxAudioCodec;

    // 小智的语音
    void OutputData(std::vector<int16_t>& data) override {
        std::lock_guard<std::mutex> lock(write_mutex_);
        output_level_ = Level(data, 9000);
        if (GUOGUO_QUIET) std::fill(data.begin(), data.end(), 0);
        BoxAudioCodec::OutputData(data);
    }

    // 本地故事和提示音。写入会按播放速度阻塞，天然控制节奏。
    void PlayMedia(std::vector<int16_t>& data) {
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (!output_enabled()) BoxAudioCodec::EnableOutput(true);
        if (GUOGUO_QUIET) std::fill(data.begin(), data.end(), 0);
        BoxAudioCodec::OutputData(data);
    }

    bool InputData(std::vector<int16_t>& data) override {
        const bool ok = BoxAudioCodec::InputData(data);
        if (!ok) return false;
        input_level_ = Level(data, 5000);
        int mic = 0, ref = 0;      // 两路交错：麦克风、喇叭回采
        for (size_t i = 0; i + 1 < data.size(); i += 2) {
            mic = std::max(mic, std::abs(static_cast<int>(data[i])));
            ref = std::max(ref, std::abs(static_cast<int>(data[i + 1])));
        }
        if (mic > mic_peak_) mic_peak_ = mic;
        if (ref > ref_peak_) ref_peak_ = ref;
        return true;
    }
    // 上次取走之后的最大音量，0~32768。写进日志，用来判断麦克风有没有在工作
    int TakeMicPeak() { return mic_peak_.exchange(0); }
    int TakeRefPeak() { return ref_peak_.exchange(0); }

    // 小智 15 秒没说话就会关喇叭省电。放故事时不能让它关。
    void EnableOutput(bool enable) override {
        if (!enable && media_active_) return;
        BoxAudioCodec::EnableOutput(enable);
    }
    void SetMediaActive(bool active) { media_active_ = active; }

    // 家长设的最大音量，对话里让它"大声点"也不会超过
    void SetMaxVolume(int percent) {
        max_volume_ = percent;
        if (output_enabled()) SetOutputVolume(percent);      // 喇叭没打开时设音量会报错，留到 EnableOutput 再生效
        else output_volume_ = std::min(output_volume_, percent);
    }
    void SetOutputVolume(int volume) override {
        volume = std::min(volume, max_volume_.load());
        if (output_enabled()) BoxAudioCodec::SetOutputVolume(volume);
        else AudioCodec::SetOutputVolume(volume);
    }
    void Start() override {
        BoxAudioCodec::Start();      // 会从设置里读回上次的音量
        output_volume_ = std::min(output_volume_, max_volume_.load());
    }

    int output_level() const { return output_level_; }
    int input_level() const { return input_level_; }

private:
    static int Level(const std::vector<int16_t>& data, int full) {
        int peak = 0;
        for (size_t i = 0; i < data.size(); i += 4) peak = std::max(peak, std::abs(static_cast<int>(data[i])));
        return std::min(100, peak * 100 / full);
    }

    std::mutex write_mutex_;
    std::atomic<bool> media_active_{false};
    std::atomic<int> max_volume_{100}, output_level_{0}, input_level_{0}, mic_peak_{0}, ref_peak_{0};
};
