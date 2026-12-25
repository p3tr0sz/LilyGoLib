#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_order_store.h"

#include "core/app/app_past_names.h"
#include "tools/host_test.h"

namespace {

typedef std::vector<std::string> Ids;

/* What survives a restart: a new AppOrderStore on the same card is the watch started again. */
class FakeCard final : public AppOrderStorage {
public:
    FileState read_file(std::string &text) override
    {
        reads++;
        if (file.empty()) return FileState::Missing;
        if (is_unreadable) return FileState::Unreadable;
        text = file;
        return FileState::Read;
    }
    bool write_file(const std::string &text) override
    {
        writes++;
        if (is_full) return false;
        file = text;
        return true;
    }
    std::vector<uint32_t> read_before_files() override { return first_firmware; }

    std::string file;
    std::vector<uint32_t> first_firmware;
    bool is_full = false;
    bool is_unreadable = false;
    int reads = 0;
    int writes = 0;
};

std::string old_file()
{
    return "{\"order\":[" + std::to_string(app_text_hash("BLE Scan")) + "," + std::to_string(app_text_hash("WiFi")) +
           "]}\n";
}

const char *const CONVERTED = "{\"order\":[\"ble-scan\",\"wifi\"]}\n";

}   // namespace

TEST(order_store_with_nothing_saved_is_empty_and_writes_nothing)
{
    FakeCard card;
    AppOrderStore store(card);
    EXPECT_TRUE(store.ids().empty());
    store.ids();
    EXPECT_EQ(card.reads, 1);
    EXPECT_EQ(card.writes, 0);
}

TEST(order_store_converts_an_old_file_once)
{
    FakeCard card;
    card.file = old_file();
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
    EXPECT_STREQ(card.file.c_str(), CONVERTED);
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
    EXPECT_STREQ(card.file.c_str(), CONVERTED);
    EXPECT_EQ(card.writes, 1);
}

TEST(order_store_keeps_the_old_file_when_converting_cannot_be_written)
{
    FakeCard card;
    card.file = old_file();
    card.is_full = true;
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
    EXPECT_TRUE(card.file == old_file());
    card.is_full = false;
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
    EXPECT_STREQ(card.file.c_str(), CONVERTED);
}

TEST(order_store_takes_over_the_order_from_before_there_were_files)
{
    FakeCard card;
    card.first_firmware = { app_text_hash("BLE Scan"), 7, app_text_hash("WiFi") };
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
    EXPECT_STREQ(card.file.c_str(), CONVERTED);
}

TEST(order_store_prefers_the_file_to_what_was_before_it)
{
    FakeCard card;
    card.file = "{\"order\":[]}\n";
    card.first_firmware = { app_text_hash("WiFi") };
    EXPECT_TRUE(AppOrderStore(card).ids().empty());
}

TEST(order_store_leaves_a_damaged_file_alone_until_the_person_saves)
{
    FakeCard card;
    card.file = "{\"order\":[\"wifi\",\"nf";
    const std::string damaged = card.file;
    AppOrderStore store(card);
    EXPECT_TRUE(store.ids().empty());
    EXPECT_STREQ(card.file.c_str(), damaged.c_str());
    EXPECT_TRUE(store.save({ "nfc", "wifi" }));
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "nfc", "wifi" }));
}

TEST(order_store_shows_the_order_from_before_files_but_keeps_a_damaged_file)
{
    FakeCard card;
    card.file = "{\"order\":[\"wifi\",\"nf";
    const std::string damaged = card.file;
    card.first_firmware = { app_text_hash("BLE Scan"), app_text_hash("WiFi") };
    for (int restart = 0; restart < 2; restart++) {
        EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
        EXPECT_STREQ(card.file.c_str(), damaged.c_str());
    }
    EXPECT_EQ(card.writes, 0);
    EXPECT_TRUE(AppOrderStore(card).save({ "wifi", "ble-scan" }));
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "wifi", "ble-scan" }));
}

TEST(order_store_saves_over_a_damaged_file_also_what_it_shows_already)
{
    FakeCard card;
    card.file = "{";
    card.first_firmware = { app_text_hash("BLE Scan"), app_text_hash("WiFi") };
    EXPECT_TRUE(AppOrderStore(card).save({ "ble-scan", "wifi" }));
    EXPECT_STREQ(card.file.c_str(), CONVERTED);
}

TEST(order_store_writes_nothing_over_a_file_it_cannot_read)
{
    FakeCard card;
    card.file = CONVERTED;
    card.is_unreadable = true;
    card.first_firmware = { app_text_hash("WiFi") };
    EXPECT_TRUE(AppOrderStore(card).ids() == Ids{ "wifi" });
    EXPECT_EQ(card.writes, 0);
    card.is_unreadable = false;
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "ble-scan", "wifi" }));
}

TEST(order_store_does_not_write_the_same_order_again)
{
    FakeCard card;
    AppOrderStore store(card);
    EXPECT_TRUE(store.save({ "nfc", "wifi" }));
    EXPECT_TRUE(store.save({ "nfc", "wifi" }));
    EXPECT_EQ(card.writes, 1);
    EXPECT_TRUE(store.save({ "wifi", "nfc" }));
    EXPECT_EQ(card.writes, 2);
}

TEST(order_store_saved_before_it_was_read_still_compares_with_the_file)
{
    FakeCard card;
    card.file = CONVERTED;
    EXPECT_TRUE(AppOrderStore(card).save({ "ble-scan", "wifi" }));
    EXPECT_EQ(card.writes, 0);
}

TEST(order_store_failed_save_keeps_the_old_file_and_retries_the_same_order)
{
    FakeCard card;
    card.file = CONVERTED;
    AppOrderStore store(card);
    card.is_full = true;
    EXPECT_FALSE(store.save({ "wifi", "ble-scan" }));
    EXPECT_STREQ(card.file.c_str(), CONVERTED);
    EXPECT_TRUE(store.ids() == (Ids{ "wifi", "ble-scan" }));
    card.is_full = false;
    EXPECT_TRUE(store.save({ "wifi", "ble-scan" }));
    EXPECT_TRUE(AppOrderStore(card).ids() == (Ids{ "wifi", "ble-scan" }));
}
#endif
