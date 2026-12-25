#include "kept_until_restart.h"

#include <new>
#include <string.h>

KeptValues &kept_values()
{
    static KeptValues values;
    return values;
}

KeptValues::Entry *KeptValues::find(const char *app_id) const
{
    for (Entry *entry = first_.get(); app_id && entry; entry = entry->next.get()) {
        if (!strcmp(entry->app_id, app_id)) return entry;
    }
    return nullptr;
}

bool KeptValues::keep(const char *app_id, const void *value, size_t size)
{
    if (!app_id || !app_id[0] || strlen(app_id) > LONGEST_ID || !value || size > MOST_BYTES) return false;
    Entry *entry = find(app_id);
    if (!entry) {
        std::unique_ptr<Entry> added(new (std::nothrow) Entry());
        if (!added) return false;
        strcpy(added->app_id, app_id);
        added->next = std::move(first_);
        first_ = std::move(added);
        entry = first_.get();
    }
    memcpy(entry->bytes, value, size);
    entry->size = size;
    return true;
}

bool KeptValues::read(const char *app_id, void *value, size_t size) const
{
    const Entry *entry = find(app_id);
    if (!entry || !value || entry->size != size) return false;
    memcpy(value, entry->bytes, size);
    return true;
}
