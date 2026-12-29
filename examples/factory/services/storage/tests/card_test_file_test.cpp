#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  card_test_file_test.cpp
 * @brief Host tests for the file of a speed test in a real folder: no file of a person is touched, none is left.
 */
#include "tools/host_test.h"

#include "real_folder.h"
#include "services/storage/card_test_file.h"

#include <fcntl.h>
#include <sys/stat.h>

namespace {

typedef std::array<uint8_t, 4096> Block;
typedef std::vector<std::string> Names;

const char *const FIRST = "lilygo-speed-test-1.tmp", *const SECOND = "lilygo-speed-test-2.tmp",
           *const THIRD = "lilygo-speed-test-3.tmp";

Block block_of(uint8_t value)
{
    Block block;
    block.fill(value);
    return block;
}

/* One test on a card of its own; its number is that of its file. */
struct Card {
    FileStep create(uint32_t test = 1)
    {
        Block block = block_of(7);
        return file.create(block.data(), block.size(), test);
    }

    FileStep append(uint8_t value)
    {
        const Block block = block_of(value);
        if (!file.open_to_write()) return FileStep::Failed;
        const FileStep written = file.write(block.data(), block.size());
        return file.close() ? written : FileStep::Failed;
    }

    /* What a test with this number has written, as it is when the power goes. */
    static std::string left_by(uint32_t test)
    {
        Card other;
        other.create(test);
        return other.folder.text_of(FIRST);
    }

    RealFolder folder;
    CardTestFile file{ folder.path.c_str() };
};

/* A file number that somebody has open. */
struct OpenFile {
    explicit OpenFile(const std::string &path) : number(open(path.c_str(), O_RDWR)) {}
    ~OpenFile() { close(number); }
    const int number;
};

}   // namespace

TEST(card_test_file_can_be_written_and_read_back)
{
    Card card;
    EXPECT_FALSE(card.file.is_there());
    EXPECT_TRUE(card.create() == FileStep::Ok);
    EXPECT_TRUE(card.file.is_there());
    EXPECT_EQ(card.folder.names(), Names{ FIRST });
    EXPECT_TRUE(card.append(2) == FileStep::Ok);
    EXPECT_TRUE(card.append(3) == FileStep::Ok);

    Block back{};
    EXPECT_TRUE(card.file.open_to_read(2 * back.size()));
    EXPECT_TRUE(card.file.read(back.data(), back.size()));
    EXPECT_TRUE(back == block_of(3));
    EXPECT_FALSE(card.file.read(back.data(), back.size()));         /* its end */
    EXPECT_TRUE(card.file.close());
    EXPECT_TRUE(card.file.open_to_read(back.size()));
    EXPECT_TRUE(card.file.read(back.data(), back.size()));
    EXPECT_TRUE(back == block_of(2));
    EXPECT_TRUE(card.file.close());

    card.file.remove();
    EXPECT_FALSE(card.file.is_there());
    EXPECT_TRUE(card.folder.names().empty());
}

TEST(card_test_file_says_at_its_start_what_it_is)
{
    Card card;
    card.create();
    EXPECT_EQ(card.folder.text_of(FIRST).find("Left behind by the SD card speed test"), 0u);
}

TEST(card_test_file_is_removed_at_any_moment)
{
    Card card;
    Block block{};
    const int next_number = next_file_number();
    for (int time = 0; time < 20; time++) {
        EXPECT_TRUE(card.create(time) == FileStep::Ok);
        if (time % 4 == 1) card.append(1);
        if (time % 4 == 2) card.file.open_to_write();
        if (time % 4 == 3) card.file.open_to_read(0);
        card.file.remove();
        card.file.remove();
        EXPECT_TRUE(card.folder.names().empty());
        EXPECT_FALSE(card.file.read(block.data(), block.size()));
        EXPECT_EQ(next_file_number(), next_number);                 /* it is closed */
    }
}

TEST(card_test_file_leaves_what_a_person_has_under_its_name)
{
    Card card;
    std::string almost = Card::left_by(1);
    almost.back() = 'x';
    card.folder.put(FIRST, "mine");
    card.folder.put(SECOND, almost);
    EXPECT_TRUE(card.create() == FileStep::Ok);
    EXPECT_EQ(card.folder.names().size(), 3u);
    card.file.remove();
    EXPECT_EQ(card.folder.names().size(), 2u);
    EXPECT_EQ(card.folder.text_of(FIRST), std::string("mine"));
    EXPECT_TRUE(card.folder.text_of(SECOND) == almost);
}

TEST(card_test_file_gives_up_when_a_person_has_all_its_names)
{
    Card card;
    card.folder.put(FIRST, "");
    card.folder.put(SECOND, "mine");
    mkdir(card.folder.path_of(THIRD).c_str(), 0775);
    EXPECT_TRUE(card.create() == FileStep::Failed);
    EXPECT_FALSE(card.file.is_there());
    EXPECT_EQ(card.folder.names().size(), 3u);
}

TEST(card_test_file_removes_what_an_earlier_test_left_when_the_power_went)
{
    Card card;
    card.folder.put(FIRST, Card::left_by(77) + "and more");
    EXPECT_TRUE(card.create(78) == FileStep::Ok);
    EXPECT_EQ(card.folder.names(), Names{ FIRST });
    EXPECT_EQ(card.folder.text_of(FIRST).size(), sizeof(Block));
    card.file.remove();
    EXPECT_TRUE(card.folder.names().empty());
}

TEST(card_test_file_removes_what_was_left_beside_the_file_of_a_person_too)
{
    Card card;
    card.folder.put(FIRST, "mine");
    card.folder.put(SECOND, Card::left_by(77) + "and more");
    const int next_number = next_file_number();
    EXPECT_TRUE(card.create(78) == FileStep::Ok);
    EXPECT_EQ(card.folder.names().size(), 2u);
    card.file.remove();
    EXPECT_EQ(card.folder.names(), Names{ FIRST });
    EXPECT_EQ(card.folder.text_of(FIRST), std::string("mine"));
    EXPECT_EQ(next_file_number(), next_number);
}

TEST(card_test_file_does_not_take_a_part_of_a_block_for_all_of_it)
{
    Card card;
    card.create();
    card.append(1);
    Block back;
    EXPECT_TRUE(card.file.open_to_read(sizeof(Block)));
    truncate(card.folder.path_of(FIRST).c_str(), sizeof(Block) + 100);
    EXPECT_FALSE(card.file.read(back.data(), back.size()));
    card.file.close();
}

/* Another card was put in between two steps, and it has a file of the same name. */
TEST(card_test_file_does_not_go_on_in_the_file_of_another_card)
{
    const std::string mine = Card::left_by(1), of_another_test = Card::left_by(2);
    const struct { const char *what; std::string text; } CASES[] = {
        { "a short one", "mine" }, { "an empty one", "" }, { "one as long", std::string(mine.size(), 'x') },
        { "ours, but longer", mine + "x" }, { "ours, but shorter", mine.substr(0, mine.size() - 1) },
        { "one as long, left behind by another test", of_another_test },
    };
    for (const auto &one : CASES) {
        Card card;
        card.create(1);
        card.folder.put(FIRST, one.text);
        const int next_number = next_file_number();
        const bool is_open = card.file.open_to_write() || card.file.open_to_read(0);
        if (is_open) printf("  it opened %s\n", one.what);
        EXPECT_FALSE(is_open);
        EXPECT_TRUE(card.append(9) == FileStep::Failed);
        EXPECT_EQ(next_file_number(), next_number);                 /* it is closed again */
        card.file.remove();
        EXPECT_EQ(next_file_number(), next_number);
        EXPECT_FALSE(card.file.is_there());
        EXPECT_TRUE(card.folder.text_of(FIRST) == one.text);
    }
}

TEST(card_test_file_is_not_made_again_by_opening_it)
{
    Card card;
    card.create();
    unlink(card.folder.path_of(FIRST).c_str());
    EXPECT_FALSE(card.file.open_to_write());
    EXPECT_FALSE(card.file.open_to_read(0));
    EXPECT_TRUE(card.folder.names().empty());
}

/* The card is mounted again past the service between two steps: all file numbers are gone, and the next file that
 * somebody opens gets the lowest one. */
TEST(card_test_file_does_not_write_with_a_number_that_others_have_since)
{
    Card card;
    card.folder.put("music.wav", "eleven byte");
    const int next_number = next_file_number();
    card.create();
    card.append(1);
    close(next_number);
    const OpenFile music(card.folder.path_of("music.wav"));
    EXPECT_EQ(music.number, next_number);
    EXPECT_TRUE(card.append(2) == FileStep::Ok);
    card.file.remove();
    EXPECT_EQ(card.folder.text_of("music.wav"), std::string("eleven byte"));
    EXPECT_EQ(card.folder.names(), Names{ "music.wav" });
}

TEST(card_test_file_on_a_full_card_says_so_and_is_removed)
{
    for (const size_t room : { size_t{ 1000 }, sizeof(Block) + 1000 }) {
        Card card;
        const SmallFiles full(room);
        const FileStep made = card.create(), written = made == FileStep::Ok ? card.append(1) : made;
        EXPECT_TRUE(written == FileStep::Full);
        EXPECT_EQ(card.folder.names().size(), room > sizeof(Block) ? 1u : 0u);
        card.file.remove();
        EXPECT_TRUE(card.folder.names().empty());
    }
}

TEST(card_test_file_that_is_out_of_reach_is_forgotten_and_not_looked_for)
{
    Card card;
    card.create();
    card.file.forget();
    EXPECT_FALSE(card.file.is_there());
    card.file.remove();
    EXPECT_EQ(card.folder.names(), Names{ FIRST });                 /* on the card that was taken out */
    EXPECT_TRUE(card.create() == FileStep::Ok);
}

TEST(card_test_file_fails_without_a_folder_and_before_it_is_made)
{
    Block block{};
    CardTestFile nowhere("/no/such/folder");
    EXPECT_TRUE(nowhere.create(block.data(), block.size(), 1) == FileStep::Failed);
    EXPECT_FALSE(nowhere.is_there());
    EXPECT_FALSE(nowhere.open_to_write());
    EXPECT_FALSE(nowhere.open_to_read(0));
    EXPECT_TRUE(nowhere.write(block.data(), block.size()) == FileStep::Failed);
    EXPECT_FALSE(nowhere.read(block.data(), block.size()));
    EXPECT_FALSE(nowhere.close());
    nowhere.remove();
    nowhere.forget();

    const std::string too_long(600, 'x');
    CardTestFile long_name(too_long.c_str());
    EXPECT_TRUE(long_name.create(block.data(), block.size(), 1) == FileStep::Failed);
}
#endif
