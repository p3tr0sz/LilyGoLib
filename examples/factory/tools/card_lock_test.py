#!/usr/bin/env python3
"""The card is mounted and unmounted only with the lock of the SPI bus, and nobody waits for that lock without an end.

The board library does not compile on the computer, so its text is read. An unmount frees what a read of another task uses."""
import re
import unittest
from pathlib import Path

from cpp_text import end_of_block, without_comments_and_strings

FACTORY = Path(__file__).resolve().parents[1]
LIBRARY = FACTORY.parents[1] / "src"
BOARDS = ("LilyGoWatchUltra", "LilyGo_LoRa_Pager")          # LilyGo_T_Deck.cpp is built by nobody here
FUNCTION = re.compile(r"^\w[^;{}()]*?(\w+)\([^;{}]*\)\s*{", re.M)
SLEEPS = {"sleep", "lightSleep"}
TAKES_THE_LOCK = r"if \(!lockSPI\(xTicksToWait\)\) {\s*(?:LILYGO_LOG_W\([^;]*;\s*)?return false;\s*}\s*"
UNMOUNTS = r"^{\s*if \(SD\.sectorSize\(\) != 0\) {\s*" + TAKES_THE_LOCK + r"SD\.end\(\);\s*unlockSPI\(\);\s*}"
MOUNTS = TAKES_THE_LOCK + (r"SD\.end\(\);\s*const bool is_mounted = SD\.begin\([^;]*\) && SD\.cardType\(\) != CARD_NONE;\s*"
                           r"unlockSPI\(\);\s*if \(!is_mounted\) {")


def code_of(path):
    return without_comments_and_strings(path.read_text())


def functions(code):
    """(name, body) of each function that begins at the left edge."""
    for start in FUNCTION.finditer(code):
        yield start[1], code[start.end() - 1:end_of_block(code, start.end() - 1)]


def functions_with(code, call):
    return [name for name, body in functions(code) for _ in re.finditer(rf"\b{call}\(", body)]


def faults_of_board(code):
    bodies = dict(functions(code))
    unmount, mount = bodies["uninstallSD"], bodies["installSD"]
    if sorted(functions_with(code, r"SD\.end")) != ["installSD", "uninstallSD"] or code.count("SD.end(") != 2:
        yield "SD.end() stands somewhere else than once in uninstallSD() and once in installSD()"
    if functions_with(code, r"SD\.begin") != ["installSD"]:
        yield "SD.begin() stands somewhere else than once in installSD()"
    if not re.search(UNMOUNTS, unmount):
        yield "SD.end() is not between the lock, with the caller's limit, and its return, or not for each mounted card"
    if not re.search(MOUNTS, mount):
        yield "installSD() does not have the lock, with the caller's limit, from the old mount to the end of the new one"
    if not re.fullmatch(r"{\s*return\s+(?:xSemaphoreTake\(_lock, xTicksToWait\) == pdTRUE|LilyGoDispArduinoSPI::lock\(xTicksToWait\));\s*}",
                        bodies["lockSPI"]):
        yield "lockSPI() does not wait as long as it is told"
    for name in sorted(SLEEPS):
        if len(re.findall(r"\buninstallSD\(", bodies[name])) != 1:
            yield f"{name}() does not unmount the card once"
    for name, body in functions(code):
        if "SD_SLEEP_WAIT" in body and name not in SLEEPS:
            yield f"{name}() waits as long as a sleep may"
        if name in SLEEPS and re.search(r"\buninstallSD\((?!SD_SLEEP_WAIT\))|\binstallSD\((?!0, SD_SLEEP_WAIT\))", body):
            yield f"{name}() does not say how long it waits"
    if "SD_SLEEP_WAIT = pdMS_TO_TICKS(1000);" not in code:
        yield "a sleep waits for something else than a second"


class TheBoardUnmountsWithTheLock(unittest.TestCase):
    def test_on_each_board(self):
        for board in BOARDS:
            with self.subTest(board):
                self.assertEqual(list(faults_of_board(code_of(LIBRARY / f"{board}.cpp"))), [])
                header = code_of(LIBRARY / f"{board}.h")
                self.assertIn("bool uninstallSD(TickType_t xTicksToWait = pdMS_TO_TICKS(100));", header)
                self.assertIn("bool installSD(uint32_t spi_freq = 0, TickType_t xTicksToWait = pdMS_TO_TICKS(100));", header)

    def test_that_a_fault_is_seen(self):
        for board in BOARDS:
            code = code_of(LIBRARY / f"{board}.cpp")
            mounting = "    if (!lockSPI(xTicksToWait)) {"                 # the first of the two
            unmounting = "        if (!lockSPI(xTicksToWait)) {"
            for right, wrong in (
                    (mounting, "    if (false) {"),
                    (mounting, "    if (!lockSPI()) {"),
                    (mounting, "    if (!lockSPI(SD_SLEEP_WAIT)) {"),
                    (unmounting, "        if (false) {"),
                    (unmounting, "        if (!lockSPI(portMAX_DELAY)) {"),
                    ("    SD.end();\n", "    SD.end();\n    unlockSPI();\n"),
                    ("    SD.end();\n", ""),
                    ("        SD.end();\n        unlockSPI();", "        unlockSPI();\n        SD.end();"),
                    ("uninstallSD(SD_SLEEP_WAIT)", "uninstallSD(portMAX_DELAY)"),
                    ("installSD(0, SD_SLEEP_WAIT)", "installSD()"),
                    ("SD.sectorSize() != 0) {", "SD.sectorSize() == 0) {"),
                    ("uninstallSD(SD_SLEEP_WAIT)", "true"),
                    ("lock(xTicksToWait)" if "::lock(xTicksToWait)" in code else "_lock, xTicksToWait", "_lock, portMAX_DELAY"),
                    ("pdMS_TO_TICKS(1000)", "portMAX_DELAY")):
                with self.subTest(board, wrong=wrong):
                    self.assertIn(right, code)
                    self.assertNotEqual(list(faults_of_board(code.replace(right, wrong, 1))), [])
            for sleep in SLEEPS:
                with self.subTest(board, without_unmount=sleep):
                    body = dict(functions(code))[sleep]
                    self.assertIn("uninstallSD(SD_SLEEP_WAIT)", body)
                    asleep = code.replace(body, body.replace("uninstallSD(SD_SLEEP_WAIT)", "true"))
                    self.assertEqual(list(faults_of_board(asleep)), [f"{sleep}() does not unmount the card once"])

    def test_that_the_lock_of_the_pager_waits_as_long_as_it_is_told(self):
        """The pager has it from its display."""
        self.assertRegex(code_of(LIBRARY / "display" / "LilyGoDispInterface.cpp"),
                         r"bool LilyGoDispArduinoSPI::lock\(TickType_t xTicksToWait\)\s*"
                         r"{\s*return xSemaphoreTake\(_lock, xTicksToWait\) == pdTRUE;\s*}")

    def test_that_the_watch_sleeps_with_power_for_a_card_that_stays_mounted(self):
        sleep = dict(functions(code_of(LIBRARY / "LilyGoWatchUltra.cpp")))["lightSleep"]
        self.assertEqual(sleep.count("powerControl(POWER_SD_CARD, false)"), 1)
        self.assertRegex(sleep, r"if \(uninstallSD\(SD_SLEEP_WAIT\)\) {\s*powerControl\(POWER_SD_CARD, false\);\s*}")


def who_mounts_past_the_service(code):
    return {name for call in ("installSD", "uninstallSD", r"SD\.begin", r"SD\.end") for name in functions_with(code, call)}


class ThePlayerLeavesTheMountAlone(unittest.TestCase):
    """Its task has no board lock: a mount there would unmount the card under a page or an upload."""

    HAL = code_of(FACTORY / "hal_interface.cpp")

    def test_only_two_lists_of_the_ui_thread_mount_the_card(self):
        self.assertEqual(who_mounts_past_the_service(self.HAL), {"lock_mounted_sd"})
        self.assertEqual(functions_with(self.HAL, "lock_mounted_sd"), ["hw_sd_list", "hw_get_network_audio_streams"])
        self.assertIn("isCardReady", dict(functions(self.HAL))["play_local_audio_stream"])

    def test_that_a_mount_of_the_player_is_seen(self):
        ready = "if (!instance.isCardReady()) {"
        self.assertIn(ready, self.HAL)
        again = self.HAL.replace(ready, "instance.installSD(); " + ready)
        self.assertIn("play_local_audio_stream", who_mounts_past_the_service(again))


def faults_of_the_players_file(code):
    start = code.index("class AudioFileSourceLocalFS ")
    file = code[start:end_of_block(code, code.index("{", start))]
    for piece in re.findall(r"\block\(\);.*?\bunlock\(\);", file, re.S):
        if "return" in piece:
            yield "a way out keeps the lock"
    unlocked = re.sub(r"\block\(\);.*?\bunlock\(\);", "", file, flags=re.S)
    yield from (f"without the lock: {access}" for access in re.findall(r"(?:_file\.|_fs->)\w+", unlocked))
    for name, call in (("lock", "lockSPI"), ("unlock", "unlockSPI")):
        if not re.search(rf"void {name}\(\)\s*{{\s*if \(_use_spi_lock\) {{\s*instance\.{call}\(\);\s*}}\s*}}", file):
            yield f"{name}() does nothing"
    if not re.search(r"filesystem = &SD;\s*use_spi_lock = true;", dict(functions(code))["play_local_audio_stream"]):
        yield "a song from the card does not take the lock"


class ThePlayerReadsWithTheLock(unittest.TestCase):
    """The unmount waits for that lock, so without it a song would be read from freed memory."""

    HAL = code_of(FACTORY / "hal_interface.cpp")

    def test_each_access_to_its_file(self):
        self.assertEqual(list(faults_of_the_players_file(self.HAL)), [])

    def test_that_a_missing_lock_is_seen(self):
        start = self.HAL.index("class AudioFileSourceLocalFS ")
        end = end_of_block(self.HAL, self.HAL.index("{", start))
        accesses = [at.start() for at in re.finditer(r"\block\(\);", self.HAL[start:end])]
        self.assertEqual(len(accesses), 6)              # open, read, seek, close, size, position
        for at in accesses:
            with self.subTest(at=self.HAL.count("\n", 0, start + at) + 1):
                without = self.HAL[:start + at] + self.HAL[start + at + len("lock();"):]
                self.assertNotEqual(list(faults_of_the_players_file(without)), [])
        for right, wrong in (("use_spi_lock = true;", "use_spi_lock = false;"), ("instance.lockSPI();", ";")):
            with self.subTest(wrong):
                self.assertNotEqual(list(faults_of_the_players_file(self.HAL[:start] + self.HAL[start:].replace(right, wrong, 1))), [])


def mounts_only_if_needed(code):
    """And waits for the bus for a second at most, as the UI thread stands still."""
    bodies = dict(functions(code))
    lists = bodies["hw_sd_list"] + bodies["hw_get_network_audio_streams"]
    return "lockSPI(" not in lists.replace("unlockSPI(", "") and re.search(
        r"bool is_mounted = hw_is_sd_insert\(\) \|\| instance\.installSD\(\);\s*"
        r"if \(is_mounted && instance\.lockSPI\(pdMS_TO_TICKS\(1000\)\)\) {\s*uint8_t sector\[512\];\s*"
        r"if \(SD\.readRAW\(sector, 0\)\) return true;\s*instance\.unlockSPI\(\);\s*is_mounted = instance\.installSD\(\);\s*"
        r"if \(is_mounted && instance\.lockSPI\(pdMS_TO_TICKS\(100\)\)\) return true;\s*}",
        bodies["lock_mounted_sd"]) is not None


class AListOfMusicLeavesAMountedCardAlone(unittest.TestCase):
    """A new mount ends a song and an upload."""

    HAL = code_of(FACTORY / "hal_interface.cpp")

    def test_unless_it_does_not_answer(self):
        self.assertTrue(mounts_only_if_needed(self.HAL))

    def test_that_a_needless_mount_or_an_endless_wait_is_seen(self):
        for right, wrong in (("hw_is_sd_insert() || instance.installSD()", "instance.installSD()"),
                             ("if (SD.readRAW(sector, 0)) return true;", ""),
                             ("lockSPI(pdMS_TO_TICKS(1000))", "lockSPI()"),
                             ("if (!lock_mounted_sd()) return false;", "instance.lockSPI();"),
                             ("if (lock_mounted_sd()) {", "if (lock_mounted_sd() && instance.lockSPI()) {")):
            with self.subTest(wrong):
                self.assertIn(right, self.HAL)
                self.assertFalse(mounts_only_if_needed(self.HAL.replace(right, wrong, 1)))


def takes_a_busy_bus_for_an_answer(hal, slot):
    """What of these two says something about the card although it never had the bus."""
    if not re.fullmatch(r"{\s*#if[^\n]*\s*return SD\.sectorSize\(\) != 0;\s*#else\s*return false;\s*#endif\s*}",
                        dict(functions(hal))["hw_is_sd_insert"]):
        yield "hw_is_sd_insert()"
    if "bool is_mounted() override { return hw_is_sd_insert(); }" not in slot:
        yield "is_mounted()"
    mount = slot[slot.index("bool mount_at(uint32_t hz) override"):]
    if "if (!instance.lockSPI(pdMS_TO_TICKS(BUS_WAIT_MS))) return false;" not in mount[:mount.index("instance.installSD(hz)")]:
        yield "mount_at()"


class ABusyBusSaysNothingAboutTheCard(unittest.TestCase):
    HAL = code_of(FACTORY / "hal_interface.cpp")
    SLOT = code_of(FACTORY / "services" / "storage" / "esp" / "card_slot_esp.cpp")

    def test_in_the_slot_of_the_watch(self):
        self.assertEqual(list(takes_a_busy_bus_for_an_answer(self.HAL, self.SLOT)), [])

    def test_that_a_wrong_answer_is_seen(self):
        size = "return SD.sectorSize() != 0;"
        self.assertEqual(self.HAL.count(size), 1)
        waits = self.HAL.replace(size, "if (!instance.lockSPI(100)) return false; const bool is_in = SD.sectorSize() != 0; "
                                       "instance.unlockSPI(); return is_in;")
        self.assertEqual(list(takes_a_busy_bus_for_an_answer(waits, self.SLOT)), ["hw_is_sd_insert()"])
        ready = self.SLOT.replace("override { return hw_is_sd_insert(); }", "override { return instance.isCardReady(); }")
        self.assertEqual(list(takes_a_busy_bus_for_an_answer(self.HAL, ready)), ["is_mounted()"])
        mount = self.SLOT.index("bool mount_at(uint32_t hz) override")
        for wrong in ("", "if (!instance.lockSPI(pdMS_TO_TICKS(BUS_WAIT_MS))) return true;"):
            silent = self.SLOT[:mount] + self.SLOT[mount:].replace(
                "if (!instance.lockSPI(pdMS_TO_TICKS(BUS_WAIT_MS))) return false;", wrong, 1)
            self.assertEqual(list(takes_a_busy_bus_for_an_answer(self.HAL, silent)), ["mount_at()"])


def ends_the_song_before_its_task(code):
    return re.search(r"if \(playerEvent\) {\s*hw_set_play_stop_async\(\);\s*hw_set_play_stop\(\);\s*}\s*audio_worker_stop\(\);",
                     dict(functions(code))["hw_sleep"]) is not None


class DeepSleepEndsTheSongFirst(unittest.TestCase):
    HAL = code_of(FACTORY / "hal_interface.cpp")

    def test_before_it_deletes_the_players_task(self):
        self.assertTrue(ends_the_song_before_its_task(self.HAL))
        self.assertEqual(functions_with(self.HAL, "audio_worker_stop"), ["hw_sleep"])

    def test_that_a_missing_stop_is_seen(self):
        for call in ("hw_set_play_stop();", "hw_set_play_stop_async();"):
            start = self.HAL.index("void hw_sleep()")
            self.assertFalse(ends_the_song_before_its_task(self.HAL[:start] + self.HAL[start:].replace(call, "", 1)))


ASKS_THE_DRIVER = re.compile(r"\b(?:disk_(?:read|write)\(sd_pdrv|SD\.(?:read|write)RAW\()")


def asks_an_unmounted_card(code):
    """The functions of USB Disk that ask the driver of the card before they know that it is there."""
    for name, body in functions(code):
        asks = ASKS_THE_DRIVER.search(body)
        if asks and "if (!is_sd_mounted()) return false;" not in body[:asks.start()]:
            yield name


class UsbDiskAsksWhetherTheCardIsMounted(unittest.TestCase):
    CODE = code_of(LIBRARY / "usb" / "USB_MSC.cpp")

    def test_before_each_access(self):
        self.assertEqual(len(ASKS_THE_DRIVER.findall(self.CODE)), 6)
        self.assertEqual(list(asks_an_unmounted_card(self.CODE)), [])

    def test_that_a_missing_question_is_seen(self):
        question = "if (!is_sd_mounted()) return false;"
        self.assertEqual(self.CODE.count(question), 2)
        self.assertEqual(list(asks_an_unmounted_card(self.CODE.replace(question, "", 1))), ["backend_read_blocks"])
        self.assertEqual(list(asks_an_unmounted_card(self.CODE.replace(question, ""))),
                         ["backend_read_blocks", "backend_write_blocks"])


if __name__ == "__main__":
    unittest.main()
