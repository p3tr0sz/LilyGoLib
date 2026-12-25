/**
 * @file  app_groups.h
 * @brief The app list's two levels: the categories that have apps, and the apps of one category.
 *
 * The watch lists a dozen categories first and the apps of one category after a tap, so no list
 * is longer than its category. Pure sorting over the apps' category names, in the person's saved
 * order; the list's rows are built from what this returns (ui_app_list.cpp).
 *
 * `categories[i]` is the category of app i, apps in list order. Category names are compared as
 * text, so they need not be the same pointers.
 */
#pragma once

#include <stdint.h>

typedef struct {
    const char *category;   /* the pointer from `order` */
    uint32_t apps;          /* how many apps it has (never 0) */
    uint32_t first;         /* its first app, as an index into `categories` */
} app_group_t;

/* The categories that have at least one app, in the order `order` names them. Returns how many
 * it wrote to out. An app whose category is not in `order` is in no group. */
uint32_t app_groups_list(const char *const *categories, uint32_t apps,
                         const char *const *order, uint32_t order_count,
                         app_group_t *out, uint32_t max);

/* The apps of one category, as indexes into `categories`, in list order. Returns how many. */
uint32_t app_group_members(const char *const *categories, uint32_t apps, const char *category,
                           uint32_t *out, uint32_t max);

/* The person reordered one category: `ids` holds every app's id in list order, `group_ids` the
 * category's ids in their new order. The category's apps keep the places the category had in the
 * whole list and take the new order among themselves; every other app stays where it was. */
void app_group_reorder(uint32_t *ids, const char *const *categories, uint32_t apps,
                       const char *category, const uint32_t *group_ids, uint32_t group_count);
