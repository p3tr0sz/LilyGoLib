/**
 * @file  hex.h
 * @brief Bytes as they stand in documents. In a vector of exactly their size, so the address sanitizer sees one read too many.
 */
#pragma once

#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace mesh {

inline std::vector<uint8_t> bytes_of(const std::string &hex)
{
    std::vector<uint8_t> bytes;
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        bytes.push_back(static_cast<uint8_t>(strtoul(hex.substr(i, 2).c_str(), nullptr, 16)));
    }
    return bytes;
}

inline std::string_view view_of(const std::vector<uint8_t> &bytes)
{
    return { reinterpret_cast<const char *>(bytes.data()), bytes.size() };
}

}   // namespace mesh
