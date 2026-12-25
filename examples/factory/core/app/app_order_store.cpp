#include "app_order_store.h"

#include "app_order.h"
#include "app_order_file.h"

const std::vector<std::string> &AppOrderStore::ids()
{
    if (!is_loaded_) load();
    is_loaded_ = true;          /* not when load() threw: then the next call reads again */
    return ids_;
}

void AppOrderStore::load()
{
    std::string text;
    const AppOrderStorage::FileState file = storage_.read_file(text);
    if (file == AppOrderStorage::FileState::Read && take_file(text)) return;
    const std::vector<uint32_t> hashes = storage_.read_before_files();
    ids_ = app_order_from_hashes(hashes.data(), hashes.size());
    if (file == AppOrderStorage::FileState::Missing && !ids_.empty()) write(ids_);
}

/* false: the text is damaged. */
bool AppOrderStore::take_file(const std::string &text)
{
    const AppOrderText order = app_order_parse(text);
    if (!order.is_whole) return false;
    ids_ = order.ids;
    is_written_ = !order.has_old_entries;
    if (!is_written_) write(ids_);
    return true;
}

bool AppOrderStore::save(const std::vector<std::string> &order)
{
    const bool is_same = order == ids();
    if (is_same && is_written_) return true;
    std::vector<std::string> kept = order;
    write(kept);
    ids_.swap(kept);            /* last: what is above throws when there is no memory for it */
    return is_written_;
}

void AppOrderStore::write(const std::vector<std::string> &order)
{
    is_written_ = false;
    is_written_ = storage_.write_file(app_order_format(order));
}
