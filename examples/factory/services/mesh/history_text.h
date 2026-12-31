/**
 * @file  history_text.h
 * @brief The nodes and messages as they stand in mesh-history.txt, one in a line, the oldest first, with tabs between the parts:
 *
 *   node     a1b2c3d4  1767139200  -87  6  0  1  ANNA  Anna's node
 *   message  a1b2c3d4  0badcafe  1767139200  0  0  1  Hello
 *
 * The number before the names of a node: 1 when it has said them, 2 more when it is ignored. Before the text of a message: what
 * became of it, its channel, and 1 when it is new. The last two are missing in files of older versions: such a message is of the
 * public channel, and not new. A line that makes no sense is passed over, so a file that was cut off gives what is left of it.
 */
#pragma once

#include "conversation.h"
#include "node_list.h"

#include <string>
#include <string_view>

namespace mesh {

std::string history_text(const NodeList &nodes, const Conversation &messages);

/* Adds them to the two lists. What was still to be sent then is not sent any more. */
void read_history(std::string_view text, NodeList &nodes, Conversation &messages);

}   // namespace mesh
