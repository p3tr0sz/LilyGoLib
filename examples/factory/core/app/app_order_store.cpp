#include "app_order_store.h"

#include "app_order.h"
#include "app_order_file.h"

const std::vector<std::string> &AppOrderStore::ids()
{
    if (!is_loaded_) load();
    return ids_;
}

void AppOrderStore::load()
{
    is_loaded_ = true;
    std::string text;
    const AppOrderStorage::FileState file = storage_.read_file(text);
    if (file == AppOrderStorage::FileState::Read && take_file(text)) return;
    const std::vector<uint32_t> hashes = storage_.read_before_files();
    ids_ = app_order_from_hashes(hashes.data(), hashes.size());
    if (file == AppOrderStorage::FileState::Missing && !ids_.empty()) write();
}

/* false: the text is damaged. */
bool AppOrderStore::take_file(const std::string &text)
{
    const AppOrderText order = app_order_parse(text);
    if (!order.is_whole) return false;
    ids_ = order.ids;
    is_written_ = !order.has_old_entries;
    if (!is_written_) write();
    return true;
}

bool AppOrderStore::save(const std::vector<std::string> &ids)
{
    if (!is_loaded_) load();
    if (is_written_ && ids == ids_) return true;
    ids_ = ids;
    return write();
}

bool AppOrderStore::write()
{
    is_written_ = storage_.write_file(app_order_format(ids_));
    return is_written_;
}
