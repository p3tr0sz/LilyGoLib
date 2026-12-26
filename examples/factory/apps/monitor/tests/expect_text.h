/**
 * @file  expect_text.h
 * @brief EXPECT_STREQ for a string that lives only during the call; a failure names both texts.
 */
#pragma once

#include "tools/host_test.h"

#include <string>

inline void expect_text(const std::string &is, const std::string &wanted)
{
    EXPECT_STREQ(is.c_str(), wanted.c_str());
}
