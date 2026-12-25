/**
 * @file  app_groups.cpp
 * @brief The app list's two levels (app_groups.h).
 */
#include "app_groups.h"

#include <string.h>

static bool in_category(const char *app_category, const char *category)
{
    return app_category && category && strcmp(app_category, category) == 0;
}

uint32_t app_groups_list(const char *const *categories, uint32_t apps,
                         const char *const *order, uint32_t order_count,
                         app_group_t *out, uint32_t max)
{
    uint32_t groups = 0;
    for (uint32_t c = 0; c < order_count && groups < max; c++) {
        app_group_t group = { order[c], 0, 0 };
        for (uint32_t i = 0; i < apps; i++) {
            if (!in_category(categories[i], order[c])) continue;
            if (group.apps++ == 0) group.first = i;
        }
        if (group.apps) out[groups++] = group;
    }
    return groups;
}

uint32_t app_group_members(const char *const *categories, uint32_t apps, const char *category,
                           uint32_t *out, uint32_t max)
{
    uint32_t members = 0;
    for (uint32_t i = 0; i < apps && members < max; i++) {
        if (in_category(categories[i], category)) out[members++] = i;
    }
    return members;
}

void app_group_reorder(uint32_t *ids, const char *const *categories, uint32_t apps,
                       const char *category, const uint32_t *group_ids, uint32_t group_count)
{
    uint32_t next = 0;
    for (uint32_t i = 0; i < apps && next < group_count; i++) {
        if (in_category(categories[i], category)) ids[i] = group_ids[next++];
    }
}
