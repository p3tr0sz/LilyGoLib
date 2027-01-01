/**
 * @file  watch_with_node.h
 * @brief A watch with its one node, an app that can open, and somebody else who wants the radio.
 */
#pragma once

#include "services/mesh/shared_node.h"

#include "core/app/tests/fake_heap.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

#include <string>

namespace mesh {

inline constexpr uint32_t TEXT = 1;
inline constexpr NodeNumber ANNA = 0xa1b2c3d4;

struct Watch;
inline Watch *s_watch = nullptr;       /* what the node is handed are functions without an argument */

/* With somebody else who wants the radio: `other` stands for an app or the desktop. */
struct Watch {
    explicit Watch(const char *settings = "{\"silent\":true,\"keep_listening\":true}", bool has_radio = true)
        : node({ has_radio, hold, radio.for_apps, heap, [](const AppMemory &memory) { return s_watch->parts(memory); }, notice, wait, mesh_test_clock })
    {
        s_watch = this;
        mesh.settings_file.text = settings;
    }
    ~Watch()
    {
        if (is_app_open) close_app();
        node.give_way();
        s_watch = nullptr;
    }

    MeshParts parts(const AppMemory &memory)
    {
        MeshParts parts = mesh.parts();
        return { parts.radio, parts.settings_file, parts.history_file, parts.kept, parts.now, parts.time_of_day, parts.random, parts.mac,
                 memory, nullptr };
    }

    static void wait(uint32_t ms) { s_mesh_test_ms += ms; }

    void run(uint32_t ms)
    {
        for (uint32_t done = 0; done < ms; done += MeshSession::TICK_MS) {
            wait(MeshSession::TICK_MS);
            node.poll();
        }
    }
    /* What the board does while it sleeps: every 10 minutes it asks. */
    void sleep(uint32_t minutes)
    {
        for (uint32_t slept = 0; slept < minutes; slept += 10) {
            wait(10 * 60 * 1000);
            if (node.is_needed_asleep()) EXPECT_TRUE(node.sleeps_on());
        }
    }
    bool open_app() { return is_app_open = node.open_for_app(&error); }
    void close_app()
    {
        is_app_open = false;
        node.app_has_closed();
    }
    void ignore_anna()
    {
        const auto session = mesh.open();
        mesh.radio.hear(packet_of(ANNA, 500, { TEXT, "Spam", false, 0 }));
        mesh::run(*session, 100);
        session->ignore(ANNA);
    }
    void hear(uint32_t id, const char *text) { mesh.radio.hear(packet_of(ANNA, id, { TEXT, text, false, 0 })); }

    FakeMesh mesh;
    FakeHeap heap;
    OneOwnerPart radio{ "LoRa radio" };
    PartHold hold{ radio, "Mesh", [] { s_watch->node.give_way(); } }, other{ radio, "somebody else", [] {} };
    resource_error_t error = {};
    std::string shown;
    bool has_room = true, is_app_open = false;
    NewTextNotice notice{ { [] { return s_watch->has_room; },
                            [](const char *title, const char *text) { s_watch->shown += std::string(title) + "|" + text + "\n"; return true; },
                            mesh_test_clock } };
    SharedNode node;
};

inline constexpr uint32_t A_MOMENT_MS = SharedNode::RESUMES_AFTER_MS + 1000;

}   // namespace mesh
