/**
 * @file  app_order_store.h
 * @brief Remembers the order the person gave the app list: read once, brought over from older
 *        firmware once, written only when it changed.
 */
#pragma once

#include <stdint.h>
#include <string>
#include <vector>

/* Where the order is kept. */
class AppOrderStorage {
public:
    enum class FileState { Missing, Unreadable, Read };

    virtual FileState read_file(std::string &text) = 0;         /* text: only when it was Read */
    virtual bool write_file(const std::string &text) = 0;       /* false: the old file is still there */
    virtual std::vector<uint32_t> read_before_files() = 0;      /* hashes of names, from the first firmware */

protected:
    ~AppOrderStorage() = default;
};

class AppOrderStore {
public:
    explicit AppOrderStore(AppOrderStorage &storage) : storage_(storage) {}

    /* Empty when the person never arranged the list. When the file is damaged or cannot be read: the
     * order from before there were files, if there is one. That file stays as it is until save(). */
    const std::vector<std::string> &ids();

    /* The new order counts at once. false: it could not be written, and saving it again retries. When memory
     * runs out it throws, and the old order goes on counting. */
    bool save(const std::vector<std::string> &order);

private:
    void load();
    bool take_file(const std::string &text);
    void write(const std::vector<std::string> &order);

    AppOrderStorage &storage_;
    std::vector<std::string> ids_;
    bool is_loaded_ = false;
    bool is_written_ = false;       /* the file holds ids_ */
};
