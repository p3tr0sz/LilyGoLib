/**
 * @file  answers.h
 * @brief What the phone is owed for what it wrote, until it reads it. They need few bytes: what they say is looked up when it is read.
 */
#pragma once

#include "phone_voice.h"

#include <array>

namespace mesh_phone {

enum class About : uint8_t { Taken, NotTaken, Outcome, Owner, Node, Metadata, Channel, Config, ModuleConfig };

struct Answer {
    About about;
    uint32_t packet_id;         /* which it answers. 0: none, it is said to put right what the app believes */
    uint32_t value;             /* an error, the number of a node, the place of a channel or the kind of a setting */
};

class Answers {
public:
    static constexpr size_t MOST = 12;

    size_t room() const { return MOST - count_; }
    void add(const Answer &answer);                         /* only while there is room */
    size_t next(PhoneVoice &voice, uint8_t *to);            /* 0: there is none */

private:
    std::array<Answer, MOST> answers_ = {};
    size_t first_ = 0, count_ = 0;
};

}   // namespace mesh_phone
