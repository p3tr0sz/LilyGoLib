#!/usr/bin/env python3
"""The boards with a BHI260AP report it as online last. They do not compile on the computer, so their text is read.

A task of its own may start the sensor, and others use it as soon as they see the flag: over a bus that is still at the speed
of the start, or before anybody listens to the signal line."""
import re
import unittest
from pathlib import Path

from cpp_text import end_of_block, without_comments_and_strings

LIBRARY = Path(__file__).resolve().parents[3] / "src"
BOARDS = ("LilyGoWatchUltra.cpp", "LilyGo_LoRa_Pager.cpp")
IS_ONLINE = re.compile(r"\w+\s*\|=\s*HW_BHI260AP_ONLINE\b")
COMES_BEFORE = ("sensor.begin(", "sensor.setRemapAxes(", "sensorSignal.begin(", "Wire.setClock(400000UL)")


def start_of_the_sensor(code):
    code = without_comments_and_strings(code)
    start = re.search(r"::initSensor\(\)\s*(?={)", code)
    return code[start.end():end_of_block(code, start.end())]


def what_comes_too_late(start):
    online = [found.start() for found in IS_ONLINE.finditer(start)]
    if len(online) != 1:
        return [f"{len(online)} places report it as online"]
    return [step for step in COMES_BEFORE if not 0 <= start.rfind(step) < online[0]]


class TheSensorIsOnlineLast(unittest.TestCase):
    def test_on_each_board(self):
        for board in BOARDS:
            with self.subTest(board):
                self.assertEqual(what_comes_too_late(start_of_the_sensor((LIBRARY / board).read_text())), [])

    def test_that_a_wrong_order_is_seen(self):
        for board in BOARDS:
            start = start_of_the_sensor((LIBRARY / board).read_text())
            flag = IS_ONLINE.search(start)[0] + ";"
            for step in COMES_BEFORE:
                with self.subTest(board, step=step):
                    early = start.replace(flag, "").replace(step, flag + step)
                    self.assertIn(step, what_comes_too_late(early))
            with self.subTest(board, step="twice"):
                self.assertEqual(what_comes_too_late(start + flag), ["2 places report it as online"])


if __name__ == "__main__":
    unittest.main()
