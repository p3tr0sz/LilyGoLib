#include "arranged_ids.h"

#include <algorithm>

bool contains(const Ids &ids, const std::string &id)
{
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

Ids joined_without_doubles(const Ids &ids, const Ids &more)
{
    Ids joined;
    for (const Ids *part : { &ids, &more }) {
        for (const std::string &id : *part) {
            if (!contains(joined, id)) joined.push_back(id);
        }
    }
    return joined;
}

/* The rows, and behind each the absent apps that were behind it. */
Ids arranged_with_absent(const Ids &rows, const Ids &before)
{
    Ids arranged;
    const auto add_absent = [&](Ids::const_iterator from) {
        for (; from != before.end() && !contains(rows, *from); ++from) arranged.push_back(*from);
    };
    add_absent(before.begin());
    for (const std::string &row : rows) {
        arranged.push_back(row);
        const auto place = std::find(before.begin(), before.end(), row);
        if (place != before.end()) add_absent(place + 1);
    }
    return arranged;
}
