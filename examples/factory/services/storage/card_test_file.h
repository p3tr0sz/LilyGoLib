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
    bool is_there() const override { return is_there_; }

private:
    static constexpr int NOT_OPEN = -1;

    bool name_it(int number);
    bool was_left_behind(const uint8_t *block, size_t bytes) const;
    bool close_it();

    const char *const folder_;
    std::array<char, 512> path_{};
    int file_ = NOT_OPEN;
    bool is_there_ = false;
};
