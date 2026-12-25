/**
 * @file  fake_order_card.h
 * @brief Where a test keeps the order of the app list.
 */
#pragma once

#include "core/app/app_order_store.h"

#include <new>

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
        if (has_no_memory_after_writing) throw std::bad_alloc();
        return true;
    }
    std::vector<uint32_t> read_before_files() override { return first_firmware; }

    std::string file;
    std::vector<uint32_t> first_firmware;
    bool is_full = false;
    bool is_unreadable = false;
    bool has_no_memory_after_writing = false;
    int reads = 0;
    int writes = 0;
};
