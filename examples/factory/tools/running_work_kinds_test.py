#!/usr/bin/env python3
"""Whoever keeps the watch on says what it is doing, and that is the right word in the question before the watch ends.

The text is read, because not all of them run on the computer: Track Log needs a satellite fix. The others are also tried on
the simulator, by running_work_test.mjs. A new writer is added here."""
import re
import unittest
from pathlib import Path

from cpp_text import without_comments_and_strings

FACTORY = Path(__file__).resolve().parents[1]
SAYS_WHAT_IT_DOES = re.compile(r"\b(?:PowerStaysOn|WorkInProgress)\b[^;(){}]*[({]\s*RunningWork::(\w+)|\.emplace\(\s*RunningWork::(\w+)")
WRITERS = {
    "services/power/power_while_growing.cpp": ["Transfer"],     # a file from another watch
    "ui_track_logger.cpp": ["Recording"],
    "web_desktop.cpp": ["Update"],
    "web_fs.cpp": ["Transfer", "Transfer"],                     # a copy, a file from the desktop
    "web_tool_link.cpp": ["Transfer"],                          # a file to another watch
    "web_tool_ota.cpp": ["Update"],
    "web_tool_recorder.cpp": ["Recording"],
    "web_tool_wardrive.cpp": ["Recording", "Recording"],       # a session that the desktop starts, one that the app starts
}


def kinds_in(code):
    return [declared or emplaced for declared, emplaced in SAYS_WHAT_IT_DOES.findall(without_comments_and_strings(code))]


class EachWriterSaysWhatItDoes(unittest.TestCase):
    def test_in_the_whole_firmware(self):
        found = {}
        for path in sorted(FACTORY.rglob("*.cpp")):
            kinds = kinds_in(path.read_text(errors="replace")) if "tests" not in path.parts else []
            if kinds:
                found[path.relative_to(FACTORY).as_posix()] = kinds
        self.assertEqual(found, WRITERS)

    def test_that_every_way_to_say_it_is_seen(self):
        self.assertEqual(kinds_in("PowerStaysOn until_written{ RunningWork::Update };"), ["Update"])
        self.assertEqual(kinds_in("const WorkInProgress session_{RunningWork::Recording};"), ["Recording"])
        self.assertEqual(kinds_in("const PowerStaysOn until_written(RunningWork::Update);"), ["Update"])
        self.assertEqual(kinds_in("std::optional<WorkInProgress> s; // PowerStaysOn a(RunningWork::Update)\n s.emplace(RunningWork::Recording);"),
                         ["Recording"])


if __name__ == "__main__":
    unittest.main()
