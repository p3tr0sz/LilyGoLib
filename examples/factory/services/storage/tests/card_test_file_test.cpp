#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  card_test_file_test.cpp
 * @brief Host tests for the file of a speed test in a real folder: no file of a person is touched, none is left.
 */
#include "tools/host_test.h"

#include "services/storage/card_test_file.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

typedef std::array<uint8_t, 4096> Block;

Block block_of(uint8_t first)
{
    Block block;
    block.fill(7);
    block[0] = first;
    return block;
}

const Block MARKED = block_of(1);

/* An empty folder that is gone with this. */
class Folder {
public:
    Folder()
    {
        const char *tmp = getenv("TMPDIR");
        path = std::string(tmp && *tmp ? tmp : "/tmp") + "/card-test-file-XXXXXX";
        if (!mkdtemp(path.data())) abort();
    }
    ~Folder()
    {
        for (const std::string &name : names()) ::remove((path + "/" + name).c_str());
        rmdir(path.c_str());
    }

    std::vector<std::string> names() const
    {
        std::vector<std::string> all;
        DIR *folder = opendir(path.c_str());
        while (const dirent *one = readdir(folder)) {
            if (one->d_name[0] != '.') all.push_back(one->d_name);
        }
        closedir(folder);
        return all;
    }

    void put(const std::string &name, const std::string &text) const
    {
        FILE *file = fopen((path + "/" + name).c_str(), "wb");
        fwrite(text.data(), 1, text.size(), file);
        fclose(file);
    }

    std::string text_of(const std::string &name) const
    {
        std::array<char, 8192> text;
        FILE *file = fopen((path + "/" + name).c_str(), "rb");
        if (!file) return "(no such file)";
        const size_t length = fread(text.data(), 1, text.size(), file);
        fclose(file);
        return std::string(text.data(), length);
    }

    std::string path;
};

std::string as_text(const Block &block)
{
    return std::string(block.begin(), block.end());
}

}   // namespace

TEST(card_test_file_can_be_written_and_read_back)
{
    Folder folder;
    CardTestFile file(folder.path.c_str());
    EXPECT_FALSE(file.is_there());
    EXPECT_TRUE(file.create(MARKED.data(), MARKED.size()) == FileStep::Ok);
    EXPECT_TRUE(file.is_there());
    EXPECT_EQ(folder.names(), std::vector<std::string>{ "lilygo-speed-test-1.tmp" });

    const Block second = block_of(2);
    EXPECT_TRUE(file.write(second.data(), second.size()) == FileStep::Ok);
    EXPECT_TRUE(file.end_writing() == FileStep::Ok);
    EXPECT_TRUE(file.start_reading());
    Block back{};
    EXPECT_TRUE(file.read(back.data(), back.size()));
    EXPECT_TRUE(back == MARKED);
    EXPECT_TRUE(file.read(back.data(), back.size()));
    EXPECT_TRUE(back == second);
    EXPECT_FALSE(file.read(back.data(), back.size()));              /* its end */
    file.remove();
    EXPECT_FALSE(file.is_there());
    EXPECT_TRUE(folder.names().empty());
}

TEST(card_test_file_is_removed_while_it_is_written_and_while_it_is_read)
{
    Folder folder;
    CardTestFile file(folder.path.c_str());
    for (int time = 0; time < 20; time++) {
        file.create(MARKED.data(), MARKED.size());
        if (time % 2) {
            file.end_writing();
            file.start_reading();
        }
        file.remove();
        file.remove();
        EXPECT_TRUE(folder.names().empty());
    }
}

TEST(card_test_file_leaves_what_a_person_has_under_its_name)
{
    Folder folder;
    const std::string almost = as_text(MARKED).substr(0, MARKED.size() - 1);
    folder.put("lilygo-speed-test-1.tmp", "mine");
    folder.put("lilygo-speed-test-2.tmp", almost + "x");
    CardTestFile file(folder.path.c_str());
    EXPECT_TRUE(file.create(MARKED.data(), MARKED.size()) == FileStep::Ok);
    EXPECT_EQ(folder.names().size(), 3u);
    file.remove();
    EXPECT_EQ(folder.names().size(), 2u);
    EXPECT_EQ(folder.text_of("lilygo-speed-test-1.tmp"), std::string("mine"));
    EXPECT_EQ(folder.text_of("lilygo-speed-test-2.tmp"), almost + "x");
}

TEST(card_test_file_gives_up_when_a_person_has_all_its_names)
{
    Folder folder;
    folder.put("lilygo-speed-test-1.tmp", "");
    folder.put("lilygo-speed-test-2.tmp", "mine");
    mkdir((folder.path + "/lilygo-speed-test-3.tmp").c_str(), 0775);
    CardTestFile file(folder.path.c_str());
    EXPECT_TRUE(file.create(MARKED.data(), MARKED.size()) == FileStep::Failed);
    EXPECT_FALSE(file.is_there());
    EXPECT_EQ(folder.names().size(), 3u);
}

TEST(card_test_file_removes_what_an_earlier_one_left_when_the_power_went)
{
    Folder folder;
    folder.put("lilygo-speed-test-1.tmp", as_text(MARKED) + "and more");
    folder.put("lilygo-speed-test-2.tmp", as_text(MARKED));
    CardTestFile file(folder.path.c_str());
    EXPECT_TRUE(file.create(MARKED.data(), MARKED.size()) == FileStep::Ok);
    file.remove();
    EXPECT_EQ(folder.names(), std::vector<std::string>{ "lilygo-speed-test-2.tmp" });
}

TEST(card_test_file_fails_without_a_folder_and_before_it_is_made)
{
    CardTestFile nowhere("/no/such/folder");
    EXPECT_TRUE(nowhere.create(MARKED.data(), MARKED.size()) == FileStep::Failed);
    EXPECT_FALSE(nowhere.is_there());

    Block block{};
    EXPECT_TRUE(nowhere.write(block.data(), block.size()) == FileStep::Failed);
    EXPECT_TRUE(nowhere.end_writing() == FileStep::Failed);
    EXPECT_FALSE(nowhere.start_reading());
    EXPECT_FALSE(nowhere.read(block.data(), block.size()));
    nowhere.remove();

    const std::string too_long(600, 'x');
    CardTestFile long_name(too_long.c_str());
    EXPECT_TRUE(long_name.create(MARKED.data(), MARKED.size()) == FileStep::Failed);
}
#endif
