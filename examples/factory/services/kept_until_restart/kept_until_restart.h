/**
 * @file  kept_until_restart.h
 * @brief Small choices an app remembers after it is closed, until the watch restarts: an app has no static variables.
 *
 *   options = kept_until_restart("ble-scan", ScanOptions());     // the defaults, if there is nothing
 *   keep_until_restart("ble-scan", options);
 *
 * UI thread only.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <type_traits>

/* One value for each app id. Takes memory with the first write of an app, and keeps it. */
class KeptValues {
public:
    static constexpr size_t MOST_BYTES = 64;        /* of one value */
    static constexpr size_t LONGEST_ID = 23;

    /* false: too large, the id is too long or empty, or no memory. What was kept before stays. */
    bool keep(const char *app_id, const void *value, size_t size);

    /* false: there is none of this size, and `value` is as before. */
    bool read(const char *app_id, void *value, size_t size) const;

private:
    struct Entry {
        std::unique_ptr<Entry> next;
        char app_id[LONGEST_ID + 1];
        size_t size;
        uint8_t bytes[MOST_BYTES];
    };

    Entry *find(const char *app_id) const;

    std::unique_ptr<Entry> first_;
};

KeptValues &kept_values();

template <typename Value> bool keep_until_restart(const char *app_id, const Value &value)
{
    static_assert(std::is_trivially_copyable<Value>::value, "plain data only: it is copied byte by byte");
    static_assert(sizeof(Value) <= KeptValues::MOST_BYTES, "too large to keep");
    return kept_values().keep(app_id, &value, sizeof(value));
}

template <typename Value> Value kept_until_restart(const char *app_id, Value defaults)
{
    static_assert(std::is_trivially_copyable<Value>::value, "plain data only: it is copied byte by byte");
    kept_values().read(app_id, &defaults, sizeof(defaults));
    return defaults;
}
