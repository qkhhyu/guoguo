// 断电睡觉时，拿起来要不要醒。不碰硬件，在电脑上测（tools/hosttest.py）。
// 放在包里、车上会一直晃，夜里翻身也会碰到。每次都亮的话，电池半天就用完了，还会吵醒孩子。
#pragma once
#include <algorithm>
#include <cstdint>
#include <ctime>
#include <utility>

struct Nap {
    int bedtime = 0;       // 晚安时间，从零点算起的分钟数
    int full_day = -1;     // 哪一天玩够了，见 Day()。没有就是 -1
    int ignored = 0;       // 连着几次被拿起来，却没人玩
    int looks = 0;         // 这一觉里，自己醒来看过几眼

    static constexpr int kStill = 30;      // 躺着没动这么多秒，再动才算被拿起来
    static constexpr int kEnough = 5;      // 连着这么多次没人玩，多半是在车上

    enum Next { kWake, kListen, kWait, kWaitLong };      // 真的醒来；接着睡，拿起来就醒；先不管它怎么动，过一分钟再看；过二十分钟再看

    static int Day(const tm& t) { return t.tm_year * 366 + t.tm_yday; }
    static bool Night(const tm& t, int bedtime) {
        const int minute = t.tm_hour * 60 + t.tm_min;
        return minute >= bedtime || minute < 6 * 60;
    }

    // shaken：是晃醒的。不是的话，就是正要睡，或者自己醒来看一眼。
    // still：上次看过以后动了，动之前躺了多少秒；没动过是 -1
    Next After(bool shaken, int still, const tm& now) const {
        const bool quiet = now.tm_year >= 125 && (Night(now, bedtime) || Day(now) == full_day);      // 不知道几点，就当不是晚上
        if (shaken && still >= kStill && !quiet) return kWake;
        if (!shaken && still < 0 && !quiet) return kListen;
        return quiet || ignored >= kEnough ? kWaitLong : kWait;
    }
};

// 醒着时，是不是被拿起来了。磕一下桌子，六轴只觉得动了一两下；拿起来会接着动
struct Lift {
    static constexpr int kMoves = 4, kWithin = 2000;      // 两秒里动四次才算
    int64_t at[kMoves] = {}, last = 0;                    // 最近几次动，上次被拿着动，都是开机后第几毫秒

    bool Moved(int64_t now) {      // 每动一次来问一次
        std::copy(at + 1, at + kMoves, at);
        at[kMoves - 1] = now;
        return now - at[0] <= kWithin && now - std::exchange(last, now) >= Nap::kStill * 1000;
    }
};
