#if defined(LIFECYCLE_HOST_TEST)
#include "services/mesh_phone/stream_frames.h"
#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace mesh_phone;

static std::vector<std::string> messages_in(const std::string &bytes)
{
    StreamFrames frames;
    std::vector<std::string> messages;
    for (const char byte : bytes) {
        if (const auto message = frames.take(static_cast<uint8_t>(byte))) messages.emplace_back(*message);
    }
    return messages;
}

static std::string framed(const std::string &message)
{
    uint8_t header[FRAME_HEADER];
    write_frame_header(message.size(), header);
    return std::string(reinterpret_cast<const char *>(header), sizeof(header)) + message;
}

TEST(frames_come_one_after_the_other)
{
    EXPECT_TRUE((messages_in(framed("one") + framed("two")) == std::vector<std::string>{ "one", "two" }));
}

TEST(frames_may_be_as_long_as_a_message_and_no_longer)
{
    const std::string longest(LONGEST_MESSAGE, 'a');
    EXPECT_TRUE(messages_in(framed(longest)) == std::vector<std::string>{ longest });
    EXPECT_TRUE(messages_in(framed(longest + "a")).empty());
}

TEST(frames_go_on_after_one_that_is_empty_or_too_long)
{
    EXPECT_TRUE(messages_in(framed("") + framed("next")) == std::vector<std::string>{ "next" });
    EXPECT_TRUE(messages_in(std::string("\x94\xc3\xff\xff", 4) + framed("next")) == std::vector<std::string>{ "next" });
}

TEST(frames_pass_over_noise)
{
    EXPECT_TRUE(messages_in("noise\xc3" + framed("one") + "\x94" + framed("two")) == (std::vector<std::string>{ "one", "two" }));
}

TEST(frames_may_hold_their_own_beginning)
{
    const std::string message("\x94\xc3\x00\x01", 4);
    EXPECT_TRUE(messages_in(framed(message)) == std::vector<std::string>{ message });
}

#endif
