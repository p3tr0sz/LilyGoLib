/**
 * @file  text_file.h
 * @brief A file of the app, as a whole: infrastructure/ has the real ones.
 */
#pragma once

#include <string>

namespace mesh {

/* All may throw std::bad_alloc. */
class TextFile {
public:
    virtual bool read(std::string &text) const = 0;             /* false: there is none that can be read */
    virtual bool exists() const = 0;                            /* also one that cannot be read, or when nobody can tell */
    virtual bool set_aside() const = 0;                         /* one that is damaged gets another name. false: there still is one,
                                                                 * which may be good: it could not be opened */
    virtual bool write(const std::string &text) const = 0;      /* false: not written */

protected:
    ~TextFile() = default;
};

}   // namespace mesh
