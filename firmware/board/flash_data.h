// 把 Flash 里的一个数据分区映射到地址空间，像普通内存一样读，不占内存。
#pragma once
#include <esp_log.h>
#include <esp_partition.h>

#include <cstdint>
#include <cstring>

inline const uint8_t* MapPartition(const char* name, const char* magic) {
    const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, name);
    const void* data = nullptr;
    esp_partition_mmap_handle_t handle;
    if (!part || esp_partition_mmap(part, 0, part->size, ESP_PARTITION_MMAP_DATA, &data, &handle) != ESP_OK || memcmp(data, magic, 4) != 0) {
        ESP_LOGE("FlashData", "The %s partition is missing or empty", name);
        return nullptr;
    }
    return static_cast<const uint8_t*>(data);
}
