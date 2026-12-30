// 声音送到喇叭之前的最后一道处理。不碰硬件，tools/hosttest.py 在电脑上检查。
//   去掉很低的声音：小喇叭发不出来，只会跟着抖，听着像破音
//   轻的放大，响的收小：故事、聊天和界面短句听着差不多响
//   特别尖的地方提前 5 毫秒压低：再响也不会削顶
//   停下或者换成别的声音时，最后一点点慢慢变轻：不会“啪”一声
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

class Louder {
public:
    // 都调到 kTarget 这么响。说的是有声音的部分的有效值，满格是 32768
    static constexpr int kTarget = 6500, kUnknown = 0, kContinue = -1;

    // 处理一段，写回原处。总会扣下最后 5～10 毫秒，看到后面的声音才知道要不要压低。
    // level：换了一段声音，就填它原来有多响，不知道填 kUnknown；接着刚才那段填 kContinue
    void Process(std::vector<int16_t>& pcm, int level = kContinue) {
        in_.swap(pcm);
        pcm.clear();
        if (level != kContinue) {
            Finish(pcm);
            energy_ = Square(level == kUnknown ? kTarget : level);
            blocks_ = level == kUnknown ? kFast : kSlow;
        }
        for (float x : in_) {
            const float y = kB * x + z1_;
            z1_ = -2 * kB * x - kA1 * y + z2_;
            z2_ = kB * x - kA2 * y;
            held_.push_back(y);
        }
        size_t at = 0;
        for (; held_.size() - at >= 2 * kBlock; at += kBlock) Block(&held_[at], pcm);
        held_.erase(held_.begin(), held_.begin() + at);
    }

    // 后面没有了：扣下的那一点慢慢变轻，接在 pcm 后面
    void Finish(std::vector<int16_t>& pcm) {
        const size_t n = held_.size();
        for (size_t i = 0; i < n; i++) pcm.push_back(static_cast<int16_t>(std::clamp(held_[i] * gain_ * (n - i) / n, -32767.0f, 32767.0f)));
        held_.clear();
        gain_ = z1_ = z2_ = 0;
    }

private:
    static constexpr int kBlock = 120, kFast = 8, kSlow = 600;                     // 一块是 24 kHz 的 5 毫秒。估计有多响：刚开始只看最近几块，慢慢变成看 1.5 秒
    static constexpr float kB = 0.967227f, kA1 = -1.933380f, kA2 = 0.935529f;      // 去掉 180 Hz 以下，每低一半弱 12 dB
    static constexpr float kLeast = 0.5f, kMost = 5, kCeiling = 27500;             // 最多收到一半、放大到五倍；最高的点留 1.5 dB
    static constexpr float kPause = 0.003f, kRise = 1.04f;                         // 比平时低 25 dB 算停顿；压低以后每 5 毫秒放回 4%
    static constexpr float Square(float x) { return x * x; }

    void Block(const float* x, std::vector<int16_t>& out) {
        float energy = 0, peak = 1;
        for (int i = 0; i < kBlock; i++) energy += Square(x[i]) / kBlock;
        for (int i = 0; i < 2 * kBlock; i++) peak = std::max(peak, std::fabs(x[i]));      // 后面 5 毫秒也一起看
        if (energy > energy_ * kPause) {
            blocks_ = std::min(blocks_ + 1, kSlow);
            energy_ += (energy - energy_) * 2 / blocks_;
        }
        float to = std::min(std::clamp(kTarget / std::sqrt(energy_), kLeast, kMost), kCeiling / peak);
        if (gain_ > 0) to = std::min(to, gain_ * kRise);
        const float from = gain_, step = (to - from) / kBlock;
        for (int i = 0; i < kBlock; i++) out.push_back(static_cast<int16_t>(x[i] * (from + step * (i + 1))));
        gain_ = to;
    }

    std::vector<int16_t> in_;
    std::vector<float> held_;               // 去掉低音以后、还没送出去的
    float z1_ = 0, z2_ = 0, gain_ = 0;      // gain_ 是 0 表示刚才没有声音，要从头慢慢变响
    float energy_ = Square(kTarget);        // 这段声音平时有多响，是有效值的平方
    int blocks_ = kFast;
};
