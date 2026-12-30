#include "category_order.h"

#include "arranged_ids.h"

#include <algorithm>
#include <iterator>

static Ids all_names()
{
    Ids names;
    for (const AppCategory category : APP_CATEGORIES) names.push_back(app_category_name(category));
    return names;
}

std::vector<const char *> categories_in_order(const Ids &saved)
{
    std::vector<const char *> ordered;
    for (const std::string &name : joined_without_doubles(saved, all_names())) {
        const auto *const known = std::find_if(std::begin(APP_CATEGORIES), std::end(APP_CATEGORIES),
                                               [&](AppCategory category) { return name == app_category_name(category); });
        if (known != std::end(APP_CATEGORIES)) ordered.push_back(app_category_name(*known));
    }
    return ordered;
}

Ids category_order_after_arranging(const Ids &saved, const Ids &rows)
{
    if (rows.empty()) return saved;
    return arranged_with_absent(rows, joined_without_doubles(saved, all_names()));
}

bool save_arranged_categories(AppOrderStore &order, const char *const *rows, size_t row_count) noexcept
{
    try {
        return order.save(category_order_after_arranging(order.ids(), Ids(rows, rows + row_count)));
    } catch (...) {
        return false;
    }
}
