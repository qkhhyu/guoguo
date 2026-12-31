// 声音出口。小智说话和本地故事共用一个喇叭，都从这里走。
#pragma once
#include "codecs/box_audio_codec.h"
#include "config.h"
#include "louder.h"

#include <esp_timer.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <functional>
#include <iterator>

// 刚才 1.5 秒里，麦克风听到的有多响。取第十响的那 10 毫秒：磕一下桌子只响一瞬间，说话会响好一会儿
struct Loudness {
    std::atomic<uint16_t> peaks[150] = {};
    unsigned at = 0;

    void Add(int peak) { peaks[at++ % 150] = static_cast<uint16_t>(peak); }      // 每 10 毫秒最响的那一下，0~32768
    int Recent() const {
        uint16_t v[150];
        std::copy(std::begin(peaks), std::end(peaks), v);
        std::nth_element(v, v + 9, v + 150, std::greater<>());
        return v[9];
    }
};

class GuoguoCodec : public BoxAudioCodec {
public:
    template <class... Args>
    explicit GuoguoCodec(Args... args) : BoxAudioCodec(args...) {
        // 音量 1～100 对应芯片的 -35～0 dB。0 dB 时正好用满，再大就会削顶
        esp_codec_dev_vol_map_t map[] = {{1, -35}, {100, 0}};
        esp_codec_dev_vol_curve_t curve = {map, 2};
        ESP_ERROR_CHECK(esp_codec_dev_set_vol_curve(output_dev_, &curve));
        const esp_timer_create_args_t idle = {.callback = [](void* codec) { static_cast<GuoguoCodec*>(codec)->FadeOut(); }, .arg = this, .dispatch_method = ESP_TIMER_TASK, .name = "fade_out", .skip_unhandled_events = true};
        ESP_ERROR_CHECK(esp_timer_create(&idle, &idle_timer_));
        if (AUDIO_CODEC_PA_PIN != GPIO_NUM_NC) gpio_set_direction(AUDIO_CODEC_PA_PIN, GPIO_MODE_OUTPUT);
    }

    // 小智的语音
    void OutputData(std::vector<int16_t>& data) override {
        std::lock_guard<std::mutex> lock(write_mutex_);
        output_level_ = Level(data, 9000);
        chat_.Process(data);
        Play(data);
    }

    // 本地故事和提示音。写入会按播放速度阻塞，天然控制节奏。level 见 Louder::Process
    void PlayMedia(std::vector<int16_t>& data, int level) {
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (!output_enabled()) EnableOutput(true);
        media_.Process(data, level);
        Play(data);
    }

    bool InputData(std::vector<int16_t>& data) override {
        if (!BoxAudioCodec::InputData(data)) return false;
        input_level_ = Level(data, 2500);
        int mic = 0, ref = 0;      // 两路交错：麦克风、喇叭回采
        for (size_t i = 0; i + 1 < data.size(); i += 2) {
            mic = std::max(mic, std::abs(static_cast<int>(data[i])));
            ref = std::max(ref, std::abs(static_cast<int>(data[i + 1])));
        }
        loudness_.Add(mic);
        if (mic > mic_peak_) mic_peak_ = mic;
        if (ref > ref_peak_) ref_peak_ = ref;
        return true;
    }
    int loudness() const { return loudness_.Recent(); }
    // 上次取走之后的最大音量，0~32768。写进日志，用来判断麦克风有没有在工作
    int TakeMicPeak() { return mic_peak_.exchange(0); }
    int TakeRefPeak() { return ref_peak_.exchange(0); }
    // 上次取走之后，小智的声音停了几次。一句话停一次是正常的；停得多就是网络没跟上，听起来断断续续
    int TakePauses() { return pauses_.exchange(0); }

    // 小智 15 秒没说话就会关喇叭省电。放故事时不能让它关。
    // 功放不交给驱动，我们自己管：音频芯片刚通电时输出会跳一下，等它稳了再给功放通电，开机才不会“啪”一声
    void EnableOutput(bool enable) override {
        if (enable == output_enabled() || (!enable && media_active_)) return;
        if (!enable) PowerAmplifier(false);
        BoxAudioCodec::EnableOutput(enable);
        if (!enable) return;
        vTaskDelay(pdMS_TO_TICKS(100));
        PowerAmplifier(true);
        vTaskDelay(pdMS_TO_TICKS(40));      // 功放醒来要 35 毫秒，早了第一个字会缺一点
    }
    void SetMediaActive(bool active) { media_active_ = active; }

    // 家长设的最大音量，对话里让它"大声点"也不会超过。0 是静音，功放断电
    void SetMaxVolume(int percent) {
        max_volume_ = percent;
        PowerAmplifier(output_enabled());
    }
    void SetOutputVolume(int volume) override {
        volume = std::min(volume, max_volume_.load());
        if (output_enabled()) BoxAudioCodec::SetOutputVolume(volume);
        else AudioCodec::SetOutputVolume(volume);      // 喇叭没打开时直接设会报错。先记着，打开时再生效
    }
    void Start() override {
        BoxAudioCodec::Start();
        output_volume_ = max_volume_;      // 每次开机都从家长设的音量开始，不管上次聊天时调到了多少
    }

    int output_level() const { return output_level_; }
    int input_level() const { return input_level_; }

private:
    static int Level(const std::vector<int16_t>& data, int full) {
        int peak = 0;
        for (size_t i = 0; i < data.size(); i += 4) peak = std::max(peak, std::abs(static_cast<int>(data[i])));
        return std::min(100, peak * 100 / full);
    }

    void Play(std::vector<int16_t>& data) {
        esp_timer_stop(idle_timer_);
        Send(data);
        esp_timer_start_once(idle_timer_, 40 * 1000);
    }

    void Send(std::vector<int16_t>& data) {
        if (data.empty()) return;
        if (GUOGUO_QUIET || max_volume_ == 0) std::fill(data.begin(), data.end(), 0);
        BoxAudioCodec::OutputData(data);
    }

    // 40 毫秒没有新的声音了。前面写进去的还有十几毫秒没放完，赶在那之前把 Louder 扣下的那一点接上，声音就是慢慢停的
    void FadeOut() {
        std::unique_lock<std::mutex> lock(write_mutex_, std::try_to_lock);
        if (!lock) return;      // 正好又来了新的声音
        std::vector<int16_t> rest;
        chat_.Finish(rest);
        if (!rest.empty()) pauses_++;
        media_.Finish(rest);
        Send(rest);
    }

    void PowerAmplifier(bool on) {
        if (AUDIO_CODEC_PA_PIN != GPIO_NUM_NC) gpio_set_level(AUDIO_CODEC_PA_PIN, on && max_volume_ > 0);
    }

    std::mutex write_mutex_;      // 保护下面三个
    Louder chat_, media_;
    esp_timer_handle_t idle_timer_ = nullptr;
    Loudness loudness_;
    std::atomic<bool> media_active_{false};
    std::atomic<int> max_volume_{100}, output_level_{0}, input_level_{0}, mic_peak_{0}, ref_peak_{0}, pauses_{0};
};
