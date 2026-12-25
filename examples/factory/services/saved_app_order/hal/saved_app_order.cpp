#include "services/saved_app_order/saved_app_order.h"

#include "hw_config.h"

#ifdef ARDUINO
#include <Preferences.h>
#else
#include <stdio.h>
#endif

static constexpr char ORDER_FILE[] = "app_order.json";
static constexpr size_t MAX_BEFORE_FILES = 64;      /* the most the first firmware saved */

namespace {

class OrderFile final : public AppOrderStorage {
public:
    FileState read_file(std::string &text) override
    {
        if (hw_config_read(ORDER_FILE, text)) return FileState::Read;
        return hw_config_exists(ORDER_FILE) ? FileState::Unreadable : FileState::Missing;
    }
    bool write_file(const std::string &text) override { return hw_config_write(ORDER_FILE, text); }

    std::vector<uint32_t> read_before_files() override
    {
        std::vector<uint32_t> hashes(MAX_BEFORE_FILES);
        const size_t size = hashes.size() * sizeof(uint32_t);
        size_t bytes = 0;
#ifdef ARDUINO
        Preferences preferences;
        if (preferences.begin("app_order", true)) {
            bytes = preferences.getBytes("order", hashes.data(), size);
            preferences.end();
        }
#else
        if (FILE *file = fopen("watch_app_order.bin", "rb")) {
            bytes = fread(hashes.data(), 1, size, file);
            fclose(file);
        }
#endif
        hashes.resize(bytes / sizeof(uint32_t));
        return hashes;
    }
};

}   // namespace

AppOrderStore &saved_app_order()
{
    static OrderFile file;
    static AppOrderStore store(file);
    return store;
}
