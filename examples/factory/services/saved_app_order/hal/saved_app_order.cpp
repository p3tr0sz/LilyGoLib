#include "services/saved_app_order/saved_app_order.h"

#include "hw_config.h"

#ifdef ARDUINO
#include <Preferences.h>
#else
#include <stdio.h>
#endif

static constexpr size_t MAX_BEFORE_FILES = 64;      /* the most the first firmware saved */

namespace {

class OrderFile : public AppOrderStorage {
public:
    explicit OrderFile(const char *name) : name_(name) {}

    FileState read_file(std::string &text) override
    {
        if (hw_config_read(name_, text)) return FileState::Read;
        return hw_config_exists(name_) ? FileState::Unreadable : FileState::Missing;
    }
    bool write_file(const std::string &text) override { return hw_config_write(name_, text); }
    std::vector<uint32_t> read_before_files() override { return {}; }

private:
    const char *const name_;
};

class AppOrderFile final : public OrderFile {
public:
    AppOrderFile() : OrderFile("app_order.json") {}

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
    static AppOrderFile file;
    static AppOrderStore store(file);
    return store;
}

AppOrderStore &saved_category_order()
{
    static OrderFile file("category_order.json");
    static AppOrderStore store(file);
    return store;
}
