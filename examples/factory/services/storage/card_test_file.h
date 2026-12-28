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

    FileStep create(const uint8_t *block, size_t bytes) override;
    FileStep write(const uint8_t *block, size_t bytes) override;
    FileStep end_writing() override;
    bool start_reading() override;
    bool read(uint8_t *block, size_t bytes) override;
    void remove() override;
    bool is_there() const override { return number_ > 0; }

private:
    typedef std::array<char, 256> Path;             /* only while it is needed: this object is in internal memory for good */

    static constexpr int NOT_OPEN = -1;

    Path path_of(int number) const;                 /* empty, which cannot be opened, if it is too long */
    bool close_it();

    const char *const folder_;
    int number_ = 0;                                /* in its name; 0: there is no file */
    int file_ = NOT_OPEN;
};
