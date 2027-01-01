/**
 * @file  new_texts.h
 * @brief Where a node says that somebody has written, and how several are told of it.
 */
#pragma once

#include "conversation.h"
#include "node.h"

namespace mesh {

class NewTexts {
public:
    virtual void heard(const Message &message, const NodeNames &from) = 0;

protected:
    ~NewTexts() = default;
};

/* Keeps them for a person who does not look. */
class Notice : public NewTexts {
public:
    virtual void seen() = 0;        /* the person has looked at them */

protected:
    ~Notice() = default;
};

/* Tells everybody who listens. */
class NewTextsToAll final : public NewTexts {
public:
    /* `told` is told as long as this lives. Not to be made or destroyed in heard(). */
    class Listener {
    public:
        Listener(NewTextsToAll &all, NewTexts &told);
        ~Listener();
        Listener(const Listener &) = delete;
        Listener &operator=(const Listener &) = delete;

    private:
        friend class NewTextsToAll;

        NewTextsToAll &all_;
        NewTexts &told_;
        mutable Listener *next_;        /* changes when a neighbour goes, also in one that is const */
    };

    NewTextsToAll() = default;
    NewTextsToAll(const NewTextsToAll &) = delete;
    NewTextsToAll &operator=(const NewTextsToAll &) = delete;

    void heard(const Message &message, const NodeNames &from) override;

private:
    Listener *first_ = nullptr;
};

}   // namespace mesh
