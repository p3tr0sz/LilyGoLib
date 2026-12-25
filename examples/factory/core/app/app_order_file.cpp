#include "app_order_file.h"

#include "app_past_names.h"

#include <stdint.h>
#include <string.h>

namespace {

/* Steps through the text; every take_ leaves the position alone when it finds something else. */
class Reader {
public:
    explicit Reader(const std::string &text) : text_(text) {}

    bool move_past(const char *wanted)
    {
        const size_t found = text_.find(wanted);
        if (found == std::string::npos) return false;
        at_ = found + strlen(wanted);
        return true;
    }

    bool take(char wanted)
    {
        skip_space();
        if (at_ >= text_.size() || text_[at_] != wanted) return false;
        at_++;
        return true;
    }

    /* An id has nothing to escape, so a backslash means the text is damaged. */
    bool take_quoted(std::string &out)
    {
        skip_space();
        if (at_ >= text_.size() || text_[at_] != '"') return false;
        const size_t end = text_.find_first_of("\"\\", at_ + 1);
        if (end == std::string::npos || text_[end] != '"') return false;
        out = text_.substr(at_ + 1, end - at_ - 1);
        at_ = end + 1;
        return true;
    }

    bool take_hash(uint32_t &out)
    {
        skip_space();
        const size_t start = at_;
        uint64_t value = 0;
        while (at_ < text_.size() && text_[at_] >= '0' && text_[at_] <= '9' && value <= UINT32_MAX) {
            value = value * 10 + static_cast<uint64_t>(text_[at_++] - '0');
        }
        out = static_cast<uint32_t>(value);
        return at_ > start && value <= UINT32_MAX;
    }

private:
    void skip_space()
    {
        while (at_ < text_.size() && strchr(" \t\r\n", text_[at_]) && text_[at_]) at_++;
    }

    const std::string &text_;
    size_t at_ = 0;
};

}   // namespace

static bool read_entry(Reader &reader, AppOrderText &order)
{
    std::string id;
    if (reader.take_quoted(id)) {
        order.ids.push_back(id);
        return true;
    }
    uint32_t hash = 0;
    if (!reader.take_hash(hash)) return false;
    order.has_old_entries = true;
    if (const char *known = app_id_of_past_name_hash(hash)) order.ids.push_back(known);
    return true;
}

static bool read_entries(Reader &reader, AppOrderText &order)
{
    if (!reader.move_past("\"order\"") || !reader.take(':') || !reader.take('[')) return false;
    if (reader.take(']')) return true;
    do {
        if (!read_entry(reader, order)) return false;
    } while (reader.take(','));
    return reader.take(']');
}

AppOrderText app_order_parse(const std::string &text)
{
    Reader reader(text);
    AppOrderText order;
    order.is_whole = read_entries(reader, order);
    return order.is_whole ? order : AppOrderText();
}

std::string app_order_format(const std::vector<std::string> &ids)
{
    std::string text = "{\"order\":[";
    const char *separator = "";
    for (const std::string &id : ids) {
        text += separator;
        text += '"' + id + '"';
        separator = ",";
    }
    return text + "]}\n";
}
