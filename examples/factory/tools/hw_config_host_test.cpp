#if defined(HW_CONFIG_HOST_TEST)
/**
 * @file  hw_config_host_test.cpp
 * @brief Host test of the settings files (hw_config.cpp): the copy on the internal flash and the one on the card.
 *
 * Build/run: examples/factory/tools/run_hw_config_host_test.sh, which names the two folders.
 */
#include "core/memory/tests/allocation_control.h"
#include "host_test.h"
#include "hw_config.h"

#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>

namespace {

const char NAME[] = "the-order-of-the-apps.json";
const std::string OLD = "{\"order\":[\"wifi\",\"nfc\"]}", NEW = "{\"order\":[\"nfc\",\"wifi\"]}";

/* The two folders, empty. */
class Watch {
public:
    Watch()
    {
        for (const std::string &root : { flash, card }) {
            mkdir(root.c_str(), 0775);
            remove(file_on(root).c_str());
        }
    }

    static std::string file_on(const std::string &root) { return root + "/config/" + NAME; }
    static std::string text_on(const std::string &root)
    {
        char text[100] = "";
        if (FILE *file = fopen(file_on(root).c_str(), "rb")) {
            fread(text, 1, sizeof(text) - 1, file);
            fclose(file);
        }
        return text;
    }

    const std::string flash = getenv("TWATCH_SIM_FLASH"), card = getenv("TWATCH_SIM_SD");
};

/* `after`: how many allocations still work. false: there were too few. */
bool write_with_little_memory(const std::string &text, size_t after)
{
    const NoMemory shortage(after);
    try {
        return hw_config_write(NAME, text);
    } catch (const std::bad_alloc &) {
        return false;
    }
}

}   // namespace

TEST(config_is_on_the_flash_and_on_the_card)
{
    Watch watch;
    EXPECT_TRUE(hw_config_write(NAME, NEW));
    EXPECT_TRUE(watch.text_on(watch.flash) == NEW);
    EXPECT_TRUE(watch.text_on(watch.card) == NEW);
}

/* The caller tells the person that it was not saved. */
TEST(config_keeps_both_old_copies_when_memory_runs_out)
{
    Watch watch;
    size_t after = 0;
    for (bool is_written = false; !is_written; after++) {
        EXPECT_TRUE(hw_config_write(NAME, OLD));
        is_written = write_with_little_memory(NEW, after);
        EXPECT_TRUE(watch.text_on(watch.flash) == (is_written ? NEW : OLD));
        EXPECT_TRUE(watch.text_on(watch.card) == (is_written ? NEW : OLD));
    }
    EXPECT_TRUE(after > 6);         /* it did run out, at more than one place */
}

TEST(config_is_put_back_on_the_flash_from_the_card)
{
    Watch watch;
    EXPECT_TRUE(hw_config_write(NAME, NEW));
    remove(watch.file_on(watch.flash).c_str());
    std::string text;
    EXPECT_TRUE(hw_config_read(NAME, text));
    EXPECT_TRUE(text == NEW);
    EXPECT_TRUE(watch.text_on(watch.flash) == NEW);
}

TEST(config_that_cannot_be_read_makes_room_for_a_new_one)
{
    Watch watch;
    EXPECT_TRUE(hw_config_set_aside(NAME));         /* there is none */
    const std::string too_long(33 * 1024, 'x');
    EXPECT_TRUE(hw_config_write(NAME, too_long));
    std::string text;
    EXPECT_FALSE(hw_config_read(NAME, text));
    EXPECT_TRUE(hw_config_set_aside(NAME));
    EXPECT_FALSE(hw_config_exists(NAME));
    EXPECT_TRUE(hw_config_write(NAME, NEW));
    EXPECT_TRUE(hw_config_read(NAME, text));
    EXPECT_TRUE(text == NEW);
    const std::string aside = std::string(NAME) + ".bad";
    EXPECT_TRUE(hw_config_exists(aside.c_str()));
    EXPECT_TRUE(hw_config_set_aside(aside.c_str()));
}

/* As when there is no memory to open it. */
TEST(config_that_cannot_be_opened_stays_where_it_is)
{
    Watch watch;
    EXPECT_TRUE(hw_config_write(NAME, NEW));
    const std::string file = watch.file_on(watch.flash);
    chmod(file.c_str(), 0);
    EXPECT_FALSE(hw_config_set_aside(NAME));
    chmod(file.c_str(), 0600);
    EXPECT_TRUE(watch.text_on(watch.flash) == NEW);
}
#endif /* HW_CONFIG_HOST_TEST */
