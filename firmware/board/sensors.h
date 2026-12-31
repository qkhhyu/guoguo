// 板上三个小芯片：电量（BQ27220）、时钟（PCF85063）、六轴（QMI8658）。
// 哪个没有回应就当它不存在，不影响开机。六轴只用来知道玩具动没动。
#pragma once
#include "nap.h"

#include <driver/i2c_master.h>

#include <atomic>
#include <cstdint>
#include <string>

class Sensors {
public:
    explicit Sensors(i2c_master_bus_handle_t bus);      // 开机时调用：时钟芯片走着就用它对时，断网也知道几点

    void EverySecond();      // 隔一会儿读一次电量；联网对过时，就把时间记进时钟芯片

    int battery() const { return battery_; }            // 0~100，读不到是 -1
    bool charging() const { return charging_; }
    bool on_battery() const;                            // 只靠电池供电。拿不准时说不是

    int Moved();                                        // 上次问过以后动了的话，动之前躺了多少秒；没动过是 -1
    bool PickedUp();                                    // 躺着没动，刚刚被拿起来了。界面隔 50 毫秒问一次
    bool StillMoving();                                 // 断电睡觉时动了一下，醒来看它是不是还在动。最多看一秒

    void BeforeNap();                                   // 断电睡觉前、醒来后调用
    void AfterNap(const char* woken_by, int looks);
    const std::string& nap() const { return nap_; }     // 刚睡醒时，是睡了多久、用了多少电，写日志用。平时是空的

    // 下面几个不碰硬件，在电脑上测（tools/hosttest.py）
    static int64_t ToSeconds(const uint8_t bcd[7]);     // 时钟芯片的 7 个寄存器 -> UTC 秒数。时间不可信时返回 -1
    static void FromSeconds(int64_t utc, uint8_t bcd[7]);
    static int Percent(int gauge, int millivolts);      // 电量计没校准过就按电压估

private:
    i2c_master_dev_handle_t Open(uint8_t address, const char* name);
    static bool Read(i2c_master_dev_handle_t dev, uint8_t reg, void* data, size_t size);
    static int Word(i2c_master_dev_handle_t dev, uint8_t reg);      // 读不到返回 -1
    void ReadBattery();
    bool WatchMotion();
    bool WriteClock(int64_t utc);

    i2c_master_bus_handle_t bus_;
    i2c_master_dev_handle_t gauge_ = nullptr, clock_ = nullptr, motion_ = nullptr;
    int motion_level_ = 1;              // 上次看到的 INT1
    Lift lift_;
    std::atomic<int> battery_{-1};
    std::atomic<bool> charging_{false};
    std::atomic<int> draining_{0};      // 连着几次看到电池在放电
    std::string nap_;
    std::string tz_;
    int64_t offset_ = 0;      // 当前时间减去开机时长。变了就说明刚联网对过时
    int seconds_ = 0;
};
