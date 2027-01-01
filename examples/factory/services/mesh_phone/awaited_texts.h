/**
 * @file  awaited_texts.h
 * @brief The texts of this watch that the phone has in this connection, and what it was told about the fate of each. With the next
 *        connection this begins anew, because nobody knows what arrived before the old one broke.
 */
#pragma once

#include "routing_error.h"
#include "services/mesh/mesh.h"

#include <array>
#include <optional>

namespace mesh_phone {

class AwaitedTexts {
public:
    /* Outlives it. */
    explicit AwaitedTexts(const mesh::MeshSession &node) : node_(node) {}

    struct Outcome {
        uint32_t id;
        RoutingError error;
    };

    void add(uint32_t id);                  /* one that is in the history. Again: its fate is open once more */
    bool has(uint32_t id) const;
    void was_answered(uint32_t id);         /* the phone knows its fate of now */

    /* A fate that the phone was not told yet, and now is. Nothing: there is none. One that is on air and was not repeated by anybody
     * has none: it may have been heard, and nobody knows. */
    std::optional<Outcome> next_outcome();

private:
    struct Awaited {
        uint32_t id;                        /* 0: an empty place */
        std::optional<RoutingError> told;
    };

    std::optional<RoutingError> fate_of(uint32_t id) const;
    bool is_free(const Awaited &place) const;

    const mesh::MeshSession &node_;
    std::array<Awaited, mesh::Conversation::MOST> texts_ = {};      /* so there is a place for each that is in the history */
};

}   // namespace mesh_phone
