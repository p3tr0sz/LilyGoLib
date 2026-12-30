/**
 * @file  new_texts.h
 * @brief Where a node says that somebody has written.
 */
#pragma once

#include "conversation.h"
#include "node.h"

namespace mesh {

class NewTexts {
public:
    virtual void heard(const Message &message, const NodeNames &from) = 0;

    /* The person has looked at them. */
    virtual void seen() = 0;

protected:
    ~NewTexts() = default;
};

}   // namespace mesh
