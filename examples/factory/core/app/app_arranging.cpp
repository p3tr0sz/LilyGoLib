#include "app_arranging.h"

#include <algorithm>

typedef std::vector<std::string> Ids;

static bool contains(const Ids &ids, const std::string &id)
{
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

/* Every app there can be, in the order the list would show it: the saved ones, then the rest. */
static Ids whole_order(const Ids &saved, const AppDescription *const *known, size_t known_count, const Ids &rows)
{
    Ids order;
    const auto add = [&](const std::string &id) {
        if (!contains(order, id)) order.push_back(id);
    };
    for (const std::string &id : saved) add(id);
    for (size_t i = 0; i < known_count; i++) add(known[i]->id);
    for (const std::string &id : rows) add(id);
    return order;
}

/* The category as the list would show it with all its apps there. */
static Ids category_before(const Ids &order, const AppDescription *const *known, size_t known_count,
                           const Ids &rows, AppCategory category)
{
    Ids ids;
    for (const std::string &id : order) {
        const bool is_known_there = std::any_of(known, known + known_count, [&](const AppDescription *app) {
            return app->category == category && id == app->id;
        });
        if (is_known_there || contains(rows, id)) ids.push_back(id);
    }
    return ids;
}

/* The rows, and behind each the absent apps that were behind it. */
static Ids with_absent(const Ids &rows, const Ids &before)
{
    Ids arranged;
    const auto add_absent = [&](Ids::const_iterator from) {
        for (; from != before.end() && !contains(rows, *from); ++from) arranged.push_back(*from);
    };
    add_absent(before.begin());
    for (const std::string &row : rows) {
        arranged.push_back(row);
        add_absent(std::find(before.begin(), before.end(), row) + 1);
    }
    return arranged;
}

Ids app_order_after_arranging(const Ids &saved, const AppDescription *const *known, size_t known_count,
                              const std::vector<const AppDescription *> &rows)
{
    if (rows.empty()) return saved;
    Ids row_ids;
    for (const AppDescription *app : rows) row_ids.push_back(app->id);

    Ids order = whole_order(saved, known, known_count, row_ids);
    const Ids before = category_before(order, known, known_count, row_ids, rows[0]->category);
    const Ids arranged = with_absent(row_ids, before);
    size_t next = 0;
    for (std::string &id : order) {
        if (contains(before, id)) id = arranged[next++];
    }
    return order;
}

bool save_arranged_apps(AppOrderStore &order, const AppDescription *const *known, size_t known_count,
                        const AppDescription *const *rows, size_t row_count) noexcept
{
    try {
        const std::vector<const AppDescription *> arranged(rows, rows + row_count);
        return order.save(app_order_after_arranging(order.ids(), known, known_count, arranged));
    } catch (...) {
        return false;
    }
}
