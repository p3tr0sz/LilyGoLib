/**
 * @file  text_file.h
 * @brief A file of the app, as a whole: infrastructure/ has the real ones.
 */
#pragma once

#include <string>

namespace mesh {

/* Both may throw std::bad_alloc. */
class TextFile {
public:
    virtual bool read(std::string &text) const = 0;             /* false: there is none that can be read */
    virtual bool exists() const = 0;                            /* also one that cannot be read */
    virtual bool write(const std::string &text) const = 0;      /* false: not written */

protected:
    ~TextFile() = default;
};

}   // namespace mesh
