/**
 * @file  packet_cipher.h
 * @brief Hides what is in a packet, and makes it readable again: AES in counter mode. There is no check whether the key was the
 *        right one: with a wrong one the result is noise.
 */
#pragma once

#include "channel.h"

namespace mesh {

/* In place. Doing it twice gives back what was there. `sender` and `packet_id` as in the header of the packet. */
void encrypt_or_decrypt(const ChannelKey &key, uint32_t sender, uint32_t packet_id, uint8_t *bytes, size_t length);

}   // namespace mesh
