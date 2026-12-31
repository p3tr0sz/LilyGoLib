/**
 * @file  arranged_ids.h
 * @brief A list of ids of which the person sees and arranges only those that are there now.
 */
#pragma once

#include <string>
#include <vector>

typedef std::vector<std::string> Ids;

bool contains(const Ids &ids, const std::string &id);
/* `ids`, then those of `more` that are not in it; each once. */
Ids joined_without_doubles(const Ids &ids, const Ids &more);

/* `rows` is the new order of what is there. An id of `before` that is absent stays behind the one it was behind, so it is in
 * its place when it returns. */
Ids arranged_with_absent(const Ids &rows, const Ids &before);
