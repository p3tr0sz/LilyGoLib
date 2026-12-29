#!/usr/bin/env python3
"""No task but the UI thread touches a file without the board lock in the code of the web server.

The UI thread unmounts the card, and has that lock while it does. Another task that is inside a read then would use memory
that the unmount has freed. This reads the text: which statement runs with the lock, not in which task a function runs.
That is said below, for the functions that need no lock."""
import re
import unittest
from pathlib import Path

from cpp_text import without_comments_and_strings

DEFINITION = re.compile(r"^[ \t]*#(?:\\\n|[^\n])*", re.M)       # and every other line for the preprocessor

FACTORY = Path(__file__).resolve().parents[1]
PLACES = ("web_*.cpp", "screen_web_server.cpp", "apps/*/web/*.cpp", "services/locked_files/*.cpp")

# Called by the UI thread alone, which has the lock in every round of its loop.
ON_THE_UI_THREAD = {
    "web_log_sd.cpp": {"sd_root", "rotate", "web_log_sd_write"},                # once a second: web_tool_system.cpp
    "web_tool_evilportal.cpp": {"setup_log_path", "evilportal_tick"},           # when the portal starts; the tick
    "web_tool_sniffer.cpp": {"begin_capture", "pcap_write_packet", "close_pcap"},   # tools_on_ui(), the tick, the app
    "web_tools_hw.cpp": {"wav_ms"},                                             # tools_on_ui() in web_tool_audio.cpp
    # web_ui_call() and the tick, both in web_tool_link.cpp
    "web_tools_hw2.cpp": {"xfer_fail", "web_hw_link_send", "web_hw_link_cancel", "link_rx_path", "web_hw_link_poll",
                          "web_hw_sim_link_rx"},
}
# On the flash, which nobody unmounts.
ON_THE_FLASH = {
    "web_core.cpp": {"save_file_atomic", "load_state", "web_server_enabled"},
    "web_tool_lora.cpp": {"cfg_load", "cfg_save"},
    "web_tool_presence.cpp": {"alarm_cfg_load", "alarm_cfg_save"},
    "web_transport_esp.cpp": {"web_plat_dev_info", "ap_credentials"},
}
# On the computer nobody frees anything at an unmount.
IN_THE_SIMULATOR = {"web_transport_posix.cpp": {"dir_for", "web_plat_random", "web_plat_dev_info", "web_plat_log", "file_size",
                                                "web_plat_download"}}
THE_LOCK_ITSELF = {name: {"web_plat_io_lock", "web_plat_io_unlock"} for name in ("web_transport_esp.cpp", "web_transport_posix.cpp")}
WITHOUT_THE_LOCK = (ON_THE_UI_THREAD, ON_THE_FLASH, IN_THE_SIMULATOR, THE_LOCK_ITSELF)

CALLS = ("fopen freopen fdopen fread fwrite fclose fflush fseek fseeko ftell ftello rewind fgets fgetc getc fputs fputc putc "
         "fprintf vfprintf fscanf setvbuf opendir readdir closedir rewinddir stat lstat fstat statvfs rename unlink remove "
         "rmdir mkdir access truncate ftruncate fsync utime").split()
TO_THE_UI_THREAD = r"\b(?:web_ui_call|web_ui_run|tools_on_ui)"
TOKEN = re.compile(rf"""
    (?P<open>{{) | (?P<close>}})
  | (?P<guard>\b(?:LockedFiles::)?Held\ \w+\()
  | (?P<take>\b(?:web_plat_io_lock|board_lock_take)\(\))
  | (?P<give>\b(?:web_plat_io_unlock|board_lock_give)\(\))
  | (?P<mutex>\bstd::(?:lock_guard|unique_lock|scoped_lock)<[^;]*?>\ \w+\()
  | (?P<whole>\bweb_files\.\w+\()
  | (?P<access>(?<![\w.>:])(?:std::|::)?(?:{"|".join(CALLS)})\s*\(|\b(?:SD|FFat)\.\w+\(|\bstd::(?:[io]?fstream|filesystem)\b|\bO_(?:RD|WR)\w+)
  | (?P<waits>{TO_THE_UI_THREAD}\(|\bweb_resp_\w+\(|\bweb_events_publish\(|\br->(?:read|write|begin|end)\(|\bhttp\.\w+\(
      |\bstream->\w+\(|\b(?:delay|vTaskDelay|sleep_ms|sleep_for|script_run|term_exec)\()
  | (?P<leaves>\b(?:return|break|continue|goto)\b)
""", re.X)
A_JOB_BEGINS = re.compile(TO_THE_UI_THREAD + r"\((?:[^;{}]*,)?\s*\[[^\]]*\]\s*(?:\(\s*\))?\s*$")
NAME = re.compile(r"(\w+)\s*\([^;{}]*\)[^;{}()]*(?::[^;{}]*)?$")
NOT_A_FUNCTION = re.compile(r"\b(?:namespace|extern|class|struct|union|enum)\b[^()=]*$")


class Block:
    def __init__(self, held, is_job):
        self.held_before, self.is_job = held, is_job    # held: how often web_plat_io_lock() was called
        self.guards = self.mutexes = 0
        self.leaves = False


def faults_in(code):
    """(function, what is wrong) for each statement of one file, as if none ran on the UI thread."""
    code = DEFINITION.sub("", without_comments_and_strings(code))
    blocks, held, function, function_at = [], 0, None, 0
    for token in TOKEN.finditer(code):
        kind, at, text = token.lastgroup, token.start(), token[0].strip()
        before = code[max(0, at - 600):at].rstrip()
        if kind == "open":
            if function is None and not NOT_A_FUNCTION.search(re.split(r"[;{}]", before)[-1]):
                name = NAME.search(re.split(r"[;}]|(?<![\w)] ){", before)[-1])
                function, function_at, held = name[1] if name else "?", len(blocks), 0
            is_job = bool(A_JOB_BEGINS.search(before)) or (bool(blocks) and blocks[-1].is_job)
            blocks.append(Block(held, is_job))
            continue
        if kind == "close":
            block = blocks.pop()
            if block.leaves:
                held = block.held_before
            if function is not None and len(blocks) == function_at:
                if held:
                    yield function, "keeps the lock"
                function, held = None, 0
            continue
        if function is None:
            continue
        has_it = held > 0 or any(block.guards for block in blocks) or blocks[-1].is_job
        if kind in ("guard", "take", "whole") and any(block.mutexes for block in blocks):
            yield function, f"takes the lock with a mutex held: {text}"
        if kind == "guard":
            blocks[-1].guards += 1
        elif kind == "take":
            held += 1
        elif kind == "give":
            held -= 1
        elif kind == "mutex":
            blocks[-1].mutexes += 1
        elif kind == "access" and not has_it:
            yield function, f"without the lock: {text}"
        elif kind == "waits" and (held > 0 or any(block.guards for block in blocks)):
            yield function, f"waits with the lock: {text}"
        elif kind == "leaves":
            if text == "return" and held > 0:
                yield function, "returns with the lock"
            if before[-1:] in (";", "{", "}"):
                blocks[-1].leaves = True
    if blocks:
        yield "?", "the braces do not match, so nothing here is known"


def needs_no_lock(name):
    return set().union(*(places.get(name, set()) for places in WITHOUT_THE_LOCK))


def files():
    return sorted({path for place in PLACES for path in FACTORY.glob(place)})


def found_in(name, code):
    return [fault for fault in faults_in(code) if fault[0] not in needs_no_lock(name)]


class NobodyTouchesAFileWithoutTheLock(unittest.TestCase):
    maxDiff = None

    def test_in_the_web_server(self):
        self.assertGreater(len(files()), 50)
        for path in files():
            with self.subTest(path.name):
                self.assertEqual(found_in(path.name, path.read_text()), [])

    def test_that_no_exception_is_left_over(self):
        for places in WITHOUT_THE_LOCK:
            for name, functions in places.items():
                with self.subTest(name):
                    self.assertEqual(functions - {function for function, _ in faults_in((FACTORY / name).read_text())}, set())


LOCK, UNLOCK = "web_plat_io_lock();", "web_plat_io_unlock();"
HELD = "const LockedFiles::Held held(web_files);"


class AFaultIsSeen(unittest.TestCase):
    def faults(self, body):
        return [what for _, what in faults_in("static bool step(web_req_t *r)\n{\n" + body + "\n}\n")]

    def test_in_a_function_of_a_few_lines(self):
        for body, what in (
                ("fclose(f);", ["without the lock: fclose("]),
                ("if (::remove(p)) return false;", ["without the lock: ::remove("]),
                ("SD.open(p);", ["without the lock: SD.open("]),
                (f"{LOCK} f = fopen(p, m); {UNLOCK} fclose(f);", ["without the lock: fclose("]),
                (f"{{ {HELD} f = fopen(p, m); }} fclose(f);", ["without the lock: fclose("]),
                (f"{LOCK} if (x) {{ {UNLOCK} return false; }} {UNLOCK} fclose(f);", ["without the lock: fclose("]),
                (f"{LOCK} fclose(f);", ["keeps the lock"]),
                (f"{LOCK} if (!f) return false; {UNLOCK}", ["returns with the lock"]),
                (f"{LOCK} r->write(r, b, n); {UNLOCK}", ["waits with the lock: r->write("]),
                (f"{HELD} web_ui_call([&] {{ x = 1; }});", ["waits with the lock: web_ui_call("]),
                (f"{HELD} web_resp_ok(r);", ["waits with the lock: web_resp_ok("]),
                (f"std::lock_guard<std::mutex> lk(s_mx); {LOCK} {UNLOCK}", [f"takes the lock with a mutex held: {LOCK[:-1]}"]),
                ("std::lock_guard<std::mutex> lk(s_mx); web_files.read(p, t, 9);", ["takes the lock with a mutex held: web_files.read("]),
                ("call([&] { fclose(f); });", ["without the lock: fclose("])):
            with self.subTest(body):
                self.assertEqual(self.faults(body), what)

    def test_and_what_is_right_is_none(self):
        for body in (f"{LOCK} fclose(f); {UNLOCK} web_resp_ok(r);",
                     f"{{ {HELD} fclose(f); }} r->end(r);",
                     f"{LOCK} if (x) {{ {UNLOCK} return false; }} fclose(f); {UNLOCK}",
                     f"for (;;) {{ {LOCK} n = fread(b, 1, 9, f); {UNLOCK} if (!n || !r->write(r, b, n)) break; }}",
                     "tools_on_ui(r, [&] { if (x) remove(p); });",
                     "web_ui_call([&] { fclose(f); });",
                     "{ std::lock_guard<std::mutex> lk(s_mx); x = 1; } web_files.read(p, t, 9);",
                     "s_sockets.remove(fd); s_mic->open(1); web_files.remove(p);"):
            with self.subTest(body):
                self.assertEqual(self.faults(body), [])

    def test_wherever_a_lock_is_missing(self):
        """Each one of the web server is taken out once."""
        tried = 0
        for path in files():
            code = without_comments_and_strings(path.read_text())
            known = set(faults_in(code))
            for lock in re.finditer(r"\bweb_plat_io_lock\(\);|\bconst (?:LockedFiles::)?Held \w+\([^;]*\);", code):
                without = code[:lock.start()] + " " * len(lock[0]) + code[lock.end():]
                with self.subTest(path.name, line=code.count("\n", 0, lock.start()) + 1):
                    self.assertNotEqual([fault for fault in faults_in(without) if fault not in known], [])
                tried += 1
        self.assertGreater(tried, 60)


if __name__ == "__main__":
    unittest.main()
