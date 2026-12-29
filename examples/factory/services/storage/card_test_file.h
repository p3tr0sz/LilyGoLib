/**
 * @file  card_test_file.h
 * @brief The file of a SpeedTest in a folder (storage.h): on the watch "/sd", in the simulator and the tests any other.
 */
#pragma once

#include "storage.h"

class CardTestFile final : public SpeedTestFile {
public:
    static constexpr int MOST_NAMES = 3;

    /* folder: kept for as long as this lives */
    explicit CardTestFile(const char *folder) : folder_(folder) {}
    CardTestFile(const CardTestFile &) = delete;
    CardTestFile &operator=(const CardTestFile &) = delete;

    FileStep create(uint8_t *block, size_t bytes, uint32_t test) override;
    bool open_to_write() override;
    bool open_to_read(uint32_t from) override;
    FileStep write(const uint8_t *block, size_t bytes) override;
    bool read(uint8_t *block, size_t bytes) override;
    bool close() override;
    void remove() override;
    void forget() override;
    bool is_there() const override { return number_ > 0; }

private:
    typedef std::array<char, 256> Path;             /* only while it is needed: this object is in internal memory for good */

    static constexpr int NOT_OPEN = -1;

    Path path_of(int number) const;                 /* empty, which cannot be opened, if it is too long */
    bool open_mine(int how, uint32_t at);
    bool is_mine(int file) const;

    const char *const folder_;
    int number_ = 0;                                /* in its name; 0: there is no file */
    uint32_t test_ = 0;                             /* in its first block */
    uint32_t length_ = 0;                           /* when it was last closed */
    uint32_t in_doubt_ = 0;                         /* bytes written since, or not written: any of them may be in it */
    bool is_written_ = true;                        /* all of these */
    int file_ = NOT_OPEN;
};
