#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  new_texts_test.cpp
 * @brief Several are told of a new message, each as long as it wants.
 */
#include "services/mesh/new_texts.h"

#include "tools/host_test.h"

#include <memory>
#include <string>

using namespace mesh;

namespace {

struct Told final : NewTexts {
    void heard(const Message &message, const NodeNames &from) override { texts += std::string(from.short_name) + ":" + message.text + " "; }
    std::string texts;
};

void say(NewTextsToAll &all, const char *text)
{
    all.heard(Conversation::message(PUBLIC_CHANNEL, 1, 1, 0, Delivery::Heard, text), names_from("Anna", "A", 1));
}

}   // namespace

TEST(mesh_new_texts_go_to_everybody_who_listens_at_the_moment)
{
    NewTextsToAll all;
    say(all, "nobody");
    Told told[3];
    std::unique_ptr<NewTextsToAll::Listener> listeners[3];
    for (int i = 0; i < 3; i++) listeners[i] = std::make_unique<NewTextsToAll::Listener>(all, told[i]);
    say(all, "three");
    listeners[1].reset();           /* in the middle, then the last, then the first */
    say(all, "two");
    listeners[2].reset();
    say(all, "one");
    listeners[0].reset();
    say(all, "none");
    EXPECT_EQ(told[0].texts, "A:three A:two A:one ");
    EXPECT_EQ(told[1].texts, "A:three ");
    EXPECT_EQ(told[2].texts, "A:three A:two ");
}
#endif
