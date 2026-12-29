#include "media_player.h"
#include "content.h"
#include "guoguo_codec.h"

#include <esp_ae_rate_cvt.h>
#include <esp_audio_simple_dec.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <impl/esp_wav_dec.h>
#include <decoder/impl/esp_mp3_dec.h>
#include <decoder/impl/esp_pcm_dec.h>

#include <sys/stat.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#define TAG "MediaPlayer"

// 正在播放的一个文件：读取、解码、混成单声道、转成喇叭的采样率
class Track {
public:
    ~Track() {
        if (rate_) esp_ae_rate_cvt_close(rate_);
        if (dec_) esp_audio_simple_dec_close(dec_);
        if (file_) fclose(file_);
        heap_caps_free(in_);
        heap_caps_free(out_);
    }

    static std::unique_ptr<Track> Open(const std::string& path, int out_rate) {
        auto t = std::unique_ptr<Track>(new Track);
        const auto dot = path.rfind('.');
        const bool wav = dot != std::string::npos && strcasecmp(path.c_str() + dot, ".wav") == 0;
        t->out_rate_ = out_rate;
        t->file_ = fopen(path.c_str(), "rb");
        if (!t->file_) {
            ESP_LOGW(TAG, "Cannot open %s", path.c_str());
            return nullptr;
        }
        struct stat st = {};
        fstat(fileno(t->file_), &st);
        t->size_ = std::max<long>(st.st_size, 1);
        t->in_ = static_cast<uint8_t*>(heap_caps_malloc(kInSize, MALLOC_CAP_SPIRAM));
        t->out_ = static_cast<uint8_t*>(heap_caps_malloc(kOutSize, MALLOC_CAP_SPIRAM));
        esp_audio_simple_dec_cfg_t cfg = {};
        cfg.dec_type = wav ? ESP_AUDIO_SIMPLE_DEC_TYPE_WAV : ESP_AUDIO_SIMPLE_DEC_TYPE_MP3;
        if (!t->in_ || !t->out_ || esp_audio_simple_dec_open(&cfg, &t->dec_) != ESP_AUDIO_ERR_OK) {
            ESP_LOGE(TAG, "Cannot start decoder for %s", path.c_str());
            return nullptr;
        }
        return t;
    }

    // 解出一小段声音。文件结束或损坏时返回 false。
    bool Next(std::vector<int16_t>& pcm) {
        pcm.clear();
        while (pcm.empty()) {
            if (pos_ == len_) {
                len_ = fread(in_, 1, kInSize, file_);
                pos_ = 0;
                if (len_ == 0) return false;
            }
            esp_audio_simple_dec_raw_t raw = {};
            raw.buffer = in_ + pos_;
            raw.len = len_ - pos_;
            raw.eos = feof(file_) != 0;
            esp_audio_simple_dec_out_t out = {};
            out.buffer = out_;
            out.len = kOutSize;
            const auto ret = esp_audio_simple_dec_process(dec_, &raw, &out);
            if (ret != ESP_AUDIO_ERR_OK) {
                ESP_LOGW(TAG, "Decode error %d", static_cast<int>(ret));
                return false;
            }
            pos_ += raw.consumed;
            if (raw.consumed == 0 && out.decoded_size == 0) pos_ = len_;      // 解不动就跳过这一块，避免死循环
            if (out.decoded_size > 0 && !Convert(out.decoded_size, pcm)) return false;
        }
        return true;
    }

    int permille() const { return static_cast<int>(static_cast<int64_t>(ftell(file_)) * 1000 / size_); }

private:
    static constexpr size_t kInSize = 4096, kOutSize = 9216;      // MP3 一帧最多 1152×2 声道×2 字节

    bool Convert(size_t bytes, std::vector<int16_t>& pcm) {
        esp_audio_simple_dec_info_t info = {};
        if (esp_audio_simple_dec_get_info(dec_, &info) != ESP_AUDIO_ERR_OK || info.bits_per_sample != 16 || info.channel < 1 || info.channel > 2) {
            ESP_LOGW(TAG, "Unsupported audio format");
            return false;
        }
        auto* s = reinterpret_cast<int16_t*>(out_);
        const size_t n = bytes / 2 / info.channel;
        if (info.channel == 2) for (size_t i = 0; i < n; i++) s[i] = static_cast<int16_t>((s[2 * i] + s[2 * i + 1]) / 2);
        if (static_cast<int>(info.sample_rate) == out_rate_) {
            pcm.assign(s, s + n);
            return true;
        }
        if (!rate_) {
            esp_ae_rate_cvt_cfg_t cfg = {};
            cfg.src_rate = info.sample_rate;
            cfg.dest_rate = static_cast<uint32_t>(out_rate_);
            cfg.channel = 1;
            cfg.bits_per_sample = 16;
            cfg.complexity = 2;
            cfg.perf_type = ESP_AE_RATE_CVT_PERF_TYPE_SPEED;
            if (esp_ae_rate_cvt_open(&cfg, &rate_) != ESP_AE_ERR_OK) {
                ESP_LOGE(TAG, "Cannot convert %u Hz", static_cast<unsigned>(info.sample_rate));
                return false;
            }
        }
        uint32_t count = 0;
        esp_ae_rate_cvt_get_max_out_sample_num(rate_, n, &count);
        pcm.resize(count);
        esp_ae_rate_cvt_process(rate_, s, n, pcm.data(), &count);
        pcm.resize(count);
        return true;
    }

    FILE* file_ = nullptr;
    long size_ = 1;
    int out_rate_ = 0;
    uint8_t *in_ = nullptr, *out_ = nullptr;
    size_t pos_ = 0, len_ = 0;
    esp_audio_simple_dec_handle_t dec_ = nullptr;
    esp_ae_rate_cvt_handle_t rate_ = nullptr;
};

MediaPlayer::MediaPlayer(GuoguoCodec* codec) : codec_(codec) {
    esp_mp3_dec_register();
    esp_pcm_dec_register();
    esp_wav_dec_register();
    queue_ = xQueueCreate(16, sizeof(Message));
    xTaskCreatePinnedToCore([](void* arg) { static_cast<MediaPlayer*>(arg)->Run(); }, "media", 6 * 1024, this, 4, nullptr, 0);
}

MediaPlayer::~MediaPlayer() = default;

void MediaPlayer::Send(Cmd cmd, const std::string* text, int a, int b, int c) {
    Message m = {cmd, a, b, c, text ? strdup(text->c_str()) : nullptr};
    if (xQueueSend(queue_, &m, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Queue full, dropped command %d", static_cast<int>(cmd));
        free(m.text);
    }
}

void MediaPlayer::PlayStory(const std::string& path) { Send(Cmd::kPlayStory, &path); }
void MediaPlayer::PauseStory() { story_playing_ = false; Send(Cmd::kPauseStory); }      // 先置标志，正在写的这一小段之后就停
void MediaPlayer::ResumeStory() { Send(Cmd::kResumeStory); }
void MediaPlayer::StopStory() { story_playing_ = false; Send(Cmd::kStopStory); }
void MediaPlayer::Say(const std::string& text) { Send(Cmd::kSay, &text); }
void MediaPlayer::Beep(int from_hz, int to_hz, int ms) { Send(Cmd::kBeep, nullptr, from_hz, to_hz, ms); }
void MediaPlayer::StopPrompt() { Send(Cmd::kStopPrompt); }

// 句子 -> 录音文件名。电脑上的 tools/sdcard.py 用同样的算法（FNV-1a）给录音起名。
std::string MediaPlayer::PromptPath(const std::string& text) {
    uint32_t h = 2166136261u;
    for (unsigned char c : text) h = (h ^ c) * 16777619u;
    char name[64];
    snprintf(name, sizeof(name), "%s/guoguo/say/%08x", Content::kRoot, static_cast<unsigned>(h));
    return name;
}

void MediaPlayer::Handle(const Message& m) {
    switch (m.cmd) {
        case Cmd::kPlayStory:
            prompt_.reset();
            story_ = Track::Open(m.text, codec_->output_sample_rate());
            story_playing_ = story_ != nullptr;
            if (!story_ && on_ended) on_ended();
            break;
        case Cmd::kPauseStory:
            break;
        case Cmd::kResumeStory:
            prompt_.reset();
            story_playing_ = story_ != nullptr;
            break;
        case Cmd::kStopStory:
            story_.reset();
            break;
        case Cmd::kSay: {
            ESP_LOGI(TAG, "Say: %s", m.text);
            if (story_playing_) break;
            const std::string base = PromptPath(m.text);
            struct stat st;
            for (const char* ext : {".mp3", ".wav"}) {
                if (stat((base + ext).c_str(), &st) != 0) continue;
                prompt_ = Track::Open(base + ext, codec_->output_sample_rate());
                break;
            }
            break;
        }
        case Cmd::kBeep:
            if (!story_playing_ && !prompt_) PlayTone(m.a, m.b, m.c);
            break;
        case Cmd::kStopPrompt:
            prompt_.reset();
            break;
    }
    free(m.text);
}

void MediaPlayer::PlayTone(int from_hz, int to_hz, int ms) {
    const int rate = codec_->output_sample_rate(), total = rate * ms / 1000;
    std::vector<int16_t> pcm(total);
    float phase = 0;
    for (int i = 0; i < total; i++) {
        const float k = static_cast<float>(i) / total;
        phase += 6.2831853f * (from_hz + (to_hz - from_hz) * k) / rate;
        if (phase > 6.2831853f) phase -= 6.2831853f;
        pcm[i] = static_cast<int16_t>(sinf(phase) * 6000 * (1 - k) * std::min(1.0f, i / 60.0f));
    }
    codec_->PlayMedia(pcm);
}

void MediaPlayer::Run() {
    std::vector<int16_t> pcm;
    int reported = -1;
    for (;;) {
        Track* track = prompt_ ? prompt_.get() : story_playing_ ? story_.get() : nullptr;
        codec_->SetMediaActive(track != nullptr);
        Message m;
        if (xQueueReceive(queue_, &m, track ? 0 : portMAX_DELAY) == pdTRUE) {
            Handle(m);
            continue;
        }
        const bool is_story = track == story_.get();
        if (track->Next(pcm)) {
            codec_->PlayMedia(pcm);
            const int p = is_story ? track->permille() : reported;
            if (is_story && p / 5 != reported / 5) {
                reported = p;
                if (on_progress) on_progress(p);
            }
        } else if (is_story) {
            story_.reset();
            story_playing_ = false;
            reported = -1;
            if (on_ended) on_ended();
        } else {
            prompt_.reset();
        }
    }
}
