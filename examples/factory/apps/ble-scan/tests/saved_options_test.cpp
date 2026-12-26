#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  saved_options_test.cpp
 * @brief The options over closing the app and over a restart, with a file that is missing, damaged or cannot be written.
 */
#include "apps/ble-scan/application/saved_options.h"

#include "apps/ble-scan/application/scan_options_text.h"
#include "core/memory/tests/allocation_control.h"
#include "tools/host_test.h"

#include <optional>

using namespace ble_scan;

namespace {

class FakeFile final : public OptionsFile {
public:
    bool read(std::string &out) const override
    {
        if (text) out = *text;
        return text.has_value();
    }

    bool write(const std::string &with) const override
    {
        writes++;
        if (is_writable) text = with;
        return is_writable;
    }

    mutable std::optional<std::string> text;
    bool is_writable = true;
    mutable int writes = 0;
};

/* The app is opened again with each call. */
struct Watch {
    std::optional<ScanOptions> load() { return SavedOptions(file, *kept).load(); }
    void save(const ScanOptions &options) { SavedOptions(file, *kept).save(options); }
    void restart() { kept = std::make_unique<KeptValues>(); }

    FakeFile file;
    std::unique_ptr<KeptValues> kept = std::make_unique<KeptValues>();
};

ScanOptions passive_every_minute()
{
    ScanOptions options;
    options.is_active = false;
    options.every = ScanEvery::Seconds60;
    return options;
}

}   // namespace

TEST(ble_saved_options_are_the_defaults_without_a_file)
{
    Watch watch;
    EXPECT_TRUE(watch.load() == ScanOptions());
    EXPECT_EQ(watch.file.writes, 0);
}

TEST(ble_saved_options_survive_closing_and_a_restart)
{
    Watch watch;
    watch.save(passive_every_minute());
    EXPECT_TRUE(watch.load() == passive_every_minute());
    watch.restart();
    EXPECT_TRUE(watch.load() == passive_every_minute());
}

TEST(ble_saved_options_are_written_only_when_they_changed)
{
    Watch watch;
    watch.save(ScanOptions());                      /* the defaults, and there is no file */
    EXPECT_EQ(watch.file.writes, 0);
    watch.save(passive_every_minute());
    watch.save(passive_every_minute());
    EXPECT_EQ(watch.file.writes, 1);
    watch.restart();
    watch.save(passive_every_minute());
    EXPECT_EQ(watch.file.writes, 1);
    watch.save(ScanOptions());
    EXPECT_EQ(watch.file.writes, 2);
    watch.restart();
    EXPECT_TRUE(watch.load() == ScanOptions());
}

TEST(ble_saved_options_that_cannot_be_written_hold_until_the_restart)
{
    Watch watch;
    watch.file.text = write_scan_options(ScanOptions());
    watch.file.is_writable = false;
    watch.save(passive_every_minute());
    EXPECT_TRUE(watch.load() == passive_every_minute());
    watch.restart();
    EXPECT_TRUE(watch.load() == ScanOptions());
}

TEST(ble_saved_options_that_could_not_be_written_are_written_with_the_next_save)
{
    Watch watch;
    watch.file.is_writable = false;
    watch.save(passive_every_minute());
    watch.file.is_writable = true;
    watch.save(passive_every_minute());
    watch.save(passive_every_minute());
    EXPECT_EQ(watch.file.writes, 2);
    watch.restart();
    EXPECT_TRUE(watch.load() == passive_every_minute());
}

TEST(ble_saved_options_of_a_damaged_file_are_its_good_part_and_a_change_mends_it)
{
    Watch watch;
    watch.file.text = "{\"active\":false,\"named_only\":fal";
    ScanOptions options = watch.load().value();
    EXPECT_FALSE(options.is_active);
    EXPECT_TRUE(options.is_named_only);
    EXPECT_EQ(watch.file.writes, 0);
    options.is_named_only = false;
    watch.save(options);
    EXPECT_EQ(*watch.file.text, write_scan_options(options));
}

TEST(ble_saved_options_that_cannot_be_read_for_lack_of_memory_are_none_and_not_the_defaults)
{
    Watch watch;
    watch.file.text = std::string(100, ' ') + write_scan_options(passive_every_minute());   /* too long to need no memory */
    {
        const NoMemory shortage;
        EXPECT_FALSE(watch.load().has_value());
    }
    EXPECT_TRUE(watch.load() == passive_every_minute());
}

/* On the watch the exception itself may end the firmware, see allocation_control.h; here it is caught. */
TEST(ble_saved_options_without_memory_throw_nothing_and_keep_what_they_can)
{
    for (size_t after = 0; after < 8; after++) {
        Watch watch;
        watch.file.text = std::string(100, ' ') + write_scan_options(ScanOptions());     /* too long to need no memory */
        {
            const NoMemory shortage(after);
            watch.load();
            watch.save(passive_every_minute());
        }
        const ScanOptions kept = watch.load().value();
        EXPECT_TRUE(kept == passive_every_minute() || kept == ScanOptions());
        watch.save(passive_every_minute());
        watch.restart();
        EXPECT_TRUE(watch.load() == passive_every_minute());
    }
}
#endif
