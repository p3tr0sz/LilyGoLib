#!/usr/bin/env python3
"""No task but the UI thread touches a file without the board lock in the code of the web server.

The UI thread unmounts the card, and has that lock while it does. Another task that is inside a read then would use memory
that the unmount has freed. This reads the text: which statement runs with the lock, not in which task a function runs.
That is said below, for the functions that need no lock; whether a request can reach one of those is checked by name.

Not seen: what a function of another file does with the lock or a mutex of its caller, a function called through a pointer, a
lambda that is kept and runs later, the methods of an Arduino File (only that there is one), and what an unmount does to a
file that is open between two blocks."""
import re
import unittest
from collections import namedtuple
from pathlib import Path

from cpp_text import without_comments_and_strings

DEFINITION = re.compile(r"^[ \t]*#(?:\\\n|[^\n])*", re.M)       # and every other line for the preprocessor

FACTORY = Path(__file__).resolve().parents[1]
PLACES = ("web_*.cpp", "screen_web_server.cpp", "apps/*/web/*.cpp", "services/locked_files/*.cpp")

# Called by the UI thread alone, which has the lock in every round of its loop.
ON_THE_UI_THREAD = {
    "web_log_sd.cpp": {"sd_root", "rotate", "web_log_sd_write"},                # once a second: web_tool_system.cpp
    "web_tool_evilportal.cpp": {"setup_log_path", "evilportal_tick"},           # when the portal starts; the tick
    "web_tool_sniffer.cpp": {"begin_capture", "pcap_write_packet", "close_pcap",    # tools_on_ui(), the tick, the app
                              "drain_queue"},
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
# Older, each to be repaired: the answer goes out with a mutex held, so a slow browser holds up whoever wants that mutex.
SENDS_WITH_A_MUTEX = {
    "web_core.cpp": {"handle_pair"},
    "web_tool_deauthflood.cpp": {"list_targets"},
    "web_tool_lora.cpp": {"log_route"},
    "web_tool_nfc.cpp": {"get_route"},
    "web_tool_presence.cpp": {"stop_monitor", "start_csi", "calibrate_csi", "disarm_alarm"},
    "web_tool_recorder.cpp": {"stop_route"},
    "web_tool_sentinel.cpp": {"stop_monitor", "handle"},
}
WITH_THE_LOCK_OF_THE_CALLER = {"locked_files.cpp": {"is_finished", "counts_for_nothing"}}
WITHOUT_THE_LOCK = (ON_THE_UI_THREAD, ON_THE_FLASH, IN_THE_SIMULATOR, THE_LOCK_ITSELF, WITH_THE_LOCK_OF_THE_CALLER)

CALLS = ("fopen freopen fdopen fread fwrite fclose fflush fseek fseeko ftell ftello rewind fgets fgetc getc fputs fputc putc "
         "fprintf vfprintf fscanf setvbuf opendir readdir closedir rewinddir stat lstat fstat statvfs rename unlink remove "
         "rmdir mkdir access truncate ftruncate fsync utime open creat").split()
TO_THE_UI_THREAD = r"\b(?:web_ui_call|web_ui_run|tools_on_ui)"
TOKEN = re.compile(rf"""
    (?P<open>{{) | (?P<close>}})
  | (?P<guard>\b(?:LockedFiles::)?Held\s+\w+\((?:web_files|files_?|\*this)\))
  | (?P<take>\b(?:web_plat_io_lock|board_lock_take)\(\))
  | (?P<give>\b(?:web_plat_io_unlock|board_lock_give)\(\))
  | (?P<mutex>\b(?:lock_guard|unique_lock|scoped_lock)\b(?:<[^;]*?>)?\s+\w+\s*\(|\b\w*(?:mx|mutex|lk|lock)\w*\.lock\(\))
  | (?P<unlock>\b\w+\.unlock\(\))
  | (?P<whole>\bweb_files\.\w+\(|\bNewFile\s+\w+\()
  | (?P<closer>\bunique_ptr<\s*(?:FILE|DIR)\b[^;=]*?>\s*\w+\s*[(=])
  | (?P<sends>\bweb_resp_\w+\(|\br->(?:read|write|begin|end)\()
  | (?P<access>\bFile\s+\w+\s*[=;(]|(?<![\w.>:])(?:std::|::)?(?:{"|".join(CALLS)})\s*\(|\b(?:SD|FFat)\.\w+\(|\bstd::(?:[io]?fstream|filesystem)\b|\bO_(?:RD|WR)\w+)
  | (?P<waits>{TO_THE_UI_THREAD}\(|\bweb_events_publish\(|\bhttp\.\w+\(|\bstream->\w+\(|\b\w+\.wait(?:_for|_until)?\(
      |\b(?:delay|vTaskDelay|usleep|sleep_ms|sleep_for|script_run|term_exec|xSemaphoreTake\w*)\()
  | (?P<leaves>\b(?:return|break|continue|goto)\b)
  | (?P<call>(?<![\w.>:])[A-Za-z_]\w*\()
""", re.X)
A_JOB_BEGINS = re.compile(TO_THE_UI_THREAD + r"\((?:[^;{}]*,)?\s*\[[^\]]*\]\s*(?:\(\s*\))?\s*$")
MADE_WITH_BRACES = re.compile(r"(\b(?:Held|NewFile|lock_guard|unique_lock|scoped_lock|File|unique_ptr)\b(?:<[^;{}]*>)?\s+\w+)\s*\{([^;{}]*)\}")
A_THREAD_BEGINS = re.compile(r"(?:\b\w*spawn\w*|\bxTaskCreate\w*|\bthread|\basync)\((?:[^;{}]*,)?\s*\[[^\]]*\]\s*(?:\(\s*\))?\s*$")
A_LOOP = re.compile(r"\b(?:for|while|switch)\s*\([^{}]*\)$|\bdo$")
STARTS_A_THREAD = re.compile(r"\b(?:web_spawn|web_plat_start_worker|xTaskCreate\w*)\(\s*(\w+)")
NAME = re.compile(r"(\w+)\s*\([^;{}]*\)[^;{}()]*(?::[^;{}]*)?$")
NOT_A_FUNCTION = re.compile(r"\b(?:namespace|extern|class|struct|union|enum)\b[^()=]*$")


class Block:
    def __init__(self, held, is_job, is_loop):
        self.held_before, self.is_job, self.is_loop = held, is_job, is_loop     # held: how often web_plat_io_lock() was called
        self.guards = self.mutexes = 0
        self.leaves = False


Step = namedtuple("Step", "function kind text locked mutexed in_job")           # in_job: on the UI thread


class CodeOfAFile:
    """Its steps in their order, those that are wrong by themselves, and which functions answer a request."""

    def __init__(self, code):
        self.steps, self.faults, self.answering = [], [], set()
        code = MADE_WITH_BRACES.sub(r"\1(\2)", DEFINITION.sub("", without_comments_and_strings(code)))
        new_files = re.findall(r"\bNewFile\s+(\w+)\(", code)
        if new_files:                                               # each of its methods takes the lock, as those of web_files
            code = re.sub(rf"\b(?:{'|'.join(new_files)})\.(?=\w+\()", "web_files.", code)
        self.threads = set(STARTS_A_THREAD.findall(code))
        self.read(code)
        self.functions = {step.function for step in self.steps}

    def that_do(self, kinds):
        """The functions with such a step outside a job for the UI thread, also through others of this file."""
        found = {step.function for step in self.steps if step.kind in kinds and not step.in_job}
        while True:
            more = {step.function for step in self.steps if step.kind == "call" and step.text in found and not step.in_job}
            if more <= found:
                return found
            found |= more

    def read(self, code):
        blocks, held, function, function_at = [], 0, None, 0
        for token in TOKEN.finditer(code):
            kind, at, text = token.lastgroup, token.start(), token[0].strip()
            before = code[max(0, at - 600):at].rstrip()
            if kind == "open":
                if function is None and not NOT_A_FUNCTION.search(re.split(r"[;{}]", before)[-1]):
                    name = NAME.search(re.split(r"[;}]|(?<![\w)] ){", before)[-1])
                    function, function_at, held = name[1] if name else "?", len(blocks), 0
                    if name and "web_req_t" in name[0]:
                        self.answering.add(function)
                is_job = bool(A_JOB_BEGINS.search(before)) or (bool(blocks) and blocks[-1].is_job and not A_THREAD_BEGINS.search(before))
                blocks.append(Block(held, is_job, bool(A_LOOP.search(before))))
                continue
            if kind == "close":
                block = blocks.pop()
                if block.leaves:
                    held = block.held_before
                if function is not None and len(blocks) == function_at:
                    if held:
                        self.faults.append((function, "keeps the lock"))
                    function, held = None, 0
                continue
            if function is None:
                continue
            guarded = any(block.guards for block in blocks)
            in_job = blocks[-1].is_job
            self.steps.append(Step(function, kind, text.rstrip("(") if kind == "call" else text, held > 0 or guarded,
                                   any(block.mutexes for block in blocks), in_job))
            if kind == "guard":
                blocks[-1].guards += 1
            elif kind == "take":
                held += 1
            elif kind == "give":
                held -= 1
            elif kind == "mutex":
                blocks[-1].mutexes += 1
            elif kind == "unlock":
                for block in reversed(blocks):
                    if block.mutexes:
                        block.mutexes -= 1
                        break
            elif kind == "closer" and not guarded and not in_job:
                self.faults.append((function, f"closes it without the lock: {text}"))
            elif kind == "leaves":
                loop = next((block for block in reversed(blocks) if block.is_loop), None)
                if text == "return" and held > 0:
                    self.faults.append((function, "returns with the lock"))
                elif text in ("break", "continue") and loop and held > loop.held_before:
                    self.faults.append((function, f"{text} with the lock"))
                if before[-1:] in (";", "{", "}"):
                    blocks[-1].leaves = True
        if blocks:
            self.faults.append(("?", "the braces do not match, so nothing here is known"))


def faults_in(code):
    """(function, what is wrong) for each statement of one file, as if none ran on the UI thread."""
    file = CodeOfAFile(code)
    faults = list(file.faults)
    takes, waits = file.that_do(("guard", "take", "whole")), file.that_do(("waits", "sends"))
    for function, kind, text, locked, mutexed, in_job in file.steps:
        if kind == "access" and not locked and not in_job:
            faults.append((function, f"without the lock: {text}"))
        if (kind in ("guard", "take", "whole") or kind == "call" and text in takes) and mutexed and not in_job:
            faults.append((function, f"takes the lock with a mutex held: {text}"))
        if (kind in ("waits", "sends") or kind == "call" and text in waits) and locked:
            faults.append((function, f"waits with the lock: {text}"))
        if kind == "sends" and mutexed:
            faults.append((function, f"sends with a mutex held: {text}"))
    return faults


def needs_no_lock(name):
    return set().union(*(places.get(name, set()) for places in WITHOUT_THE_LOCK))


def files():
    return sorted({path for place in PLACES for path in FACTORY.glob(place)})


def found_in(name, code):
    known = SENDS_WITH_A_MUTEX.get(name, set())
    return [(function, what) for function, what in faults_in(code)
            if function not in needs_no_lock(name) and not (function in known and what.startswith("sends with a mutex"))]


def reached_by_a_request(code_of):
    """(file, function) of all that a request or a task of its own calls without a job for the UI thread between them. By name:
    one of the same file, or else each of that name in the files of the web server."""
    reached = set()
    to_do = [(name, function) for name, code in code_of.items() for function in code.answering | (code.threads & code.functions)]
    while to_do:
        name, function = place = to_do.pop()
        if place in reached:
            continue
        reached.add(place)
        for step in code_of[name].steps:
            if step.function == function and step.kind == "call" and not step.in_job:
                places = [name] if step.text in code_of[name].functions else code_of
                to_do += [(other, step.text) for other in places if step.text in code_of[other].functions]
    return reached


class NobodyTouchesAFileWithoutTheLock(unittest.TestCase):
    maxDiff = None

    def test_in_the_web_server(self):
        self.assertGreater(len(files()), 50)
        for path in files():
            with self.subTest(path.name):
                self.assertEqual(found_in(path.name, path.read_text()), [])

    def test_that_no_request_reaches_what_only_the_ui_thread_may_call(self):
        reached = reached_by_a_request({path.name: CodeOfAFile(path.read_text()) for path in files()})
        self.assertGreater(len(reached), 300)
        self.assertEqual({place for place in reached if place[1] in ON_THE_UI_THREAD.get(place[0], ())}, set())

    def test_that_no_exception_is_left_over(self):
        for name, functions in SENDS_WITH_A_MUTEX.items():
            faults = faults_in((FACTORY / name).read_text())
            self.assertEqual(functions, {function for function, what in faults if what.startswith("sends with a mutex")}, name)
        for places in WITHOUT_THE_LOCK:
            for name, functions in places.items():
                with self.subTest(name):
                    code = next(path for path in files() if path.name == name).read_text()
                    self.assertEqual(functions - {function for function, _ in faults_in(code)}, set())


FOR_MORE_THAN_ACCESS = {"locked_files.cpp": ("saved_in",), "web_tool_totp.cpp": ("load_accounts", "change_accounts")}
LOCK, UNLOCK = "web_plat_io_lock();", "web_plat_io_unlock();"
HELD = "const LockedFiles::Held held(web_files);"


class AFaultIsSeen(unittest.TestCase):
    def faults(self, body, before=""):
        return [what for _, what in faults_in(before + "static bool step(web_req_t *r)\n{\n" + body + "\n}\n")]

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
                ("std::lock_guard lk{s_mx}; web_files.read(p, t, 9);", ["takes the lock with a mutex held: web_files.read("]),
                ("s_mx.lock(); web_files.read(p, t, 9); s_mx.unlock();", ["takes the lock with a mutex held: web_files.read("]),
                ("LockedFiles::NewFile csv(web_files, p); { std::lock_guard<std::mutex> lk(s_mx); csv.append(t); }",
                 ["takes the lock with a mutex held: web_files.append("]),
                ("std::lock_guard<std::mutex> lk(s_mx); web_resp_ok(r);", ["sends with a mutex held: web_resp_ok("]),
                (f"for (;;) {{ {LOCK} if (x) break; {UNLOCK} }}", ["break with the lock"]),
                (f"std::unique_ptr<FILE, int (*)(FILE *)> f(nullptr, fclose); {{ {HELD} f.reset(fopen(p, m)); }}",
                 ["closes it without the lock: unique_ptr<FILE, int (*)(FILE *)> f("]),
                ("const LockedFiles::Held held(others); fclose(f);", ["without the lock: fclose("]),
                (f"{HELD} s_cv.wait(lk);", ["waits with the lock: s_cv.wait("]),
                (f"{HELD} xSemaphoreTake(s_done, 9);", ["waits with the lock: xSemaphoreTake("]),
                ("int fd = open(p, flags);", ["without the lock: open("]),
                ("File file = card.open(p);", ["without the lock: File file ="]),
                ("tools_on_ui(r, [&] { web_plat_spawn([&] { fclose(f); }); });", ["without the lock: fclose("]),
                ("call([&] { fclose(f); });", ["without the lock: fclose("])):
            with self.subTest(body):
                self.assertEqual(self.faults(body), what)

    def test_through_other_functions_of_the_file(self):
        load = "static void load(int l)\n{\n web_files.read(p, t, 9);\n}\nstatic void all(void)\n{\n load(1);\n}\n"
        tell = "static void tell(void)\n{\n web_ui_call([] { x = 1; });\n}\n"
        mutex = "std::lock_guard<std::mutex> lk(s_mx);"
        self.assertEqual(self.faults(f"{mutex} all();", load), ["takes the lock with a mutex held: all"])
        self.assertEqual(self.faults(f"{HELD} tell();", tell), ["waits with the lock: tell"])
        self.assertEqual(self.faults(f"{{ {mutex} x = 1; }} all(); tell();", load + tell), [])
        self.assertEqual(self.faults(f"web_ui_call([&] {{ {mutex} all(); }});", load), [])

    def test_a_request_that_reaches_what_is_for_the_ui_thread(self):
        def reached(body):
            return reached_by_a_request({"a.cpp": CodeOfAFile("void route(web_req_t *r)\n{\n" + body + "\n}\n"),
                                         "b.cpp": CodeOfAFile("void cancel(void)\n{\n fclose(f);\n}\n")})
        self.assertIn(("b.cpp", "cancel"), reached("cancel();"))
        self.assertNotIn(("b.cpp", "cancel"), reached("web_ui_call([&] { cancel(); });"))

    def test_and_what_is_right_is_none(self):
        for body in (f"{LOCK} fclose(f); {UNLOCK} web_resp_ok(r);",
                     f"{{ {HELD} fclose(f); }} r->end(r);",
                     f"{LOCK} if (x) {{ {UNLOCK} return false; }} fclose(f); {UNLOCK}",
                     f"for (;;) {{ {LOCK} n = fread(b, 1, 9, f); {UNLOCK} if (!n || !r->write(r, b, n)) break; }}",
                     "tools_on_ui(r, [&] { if (x) remove(p); });",
                     "web_ui_call([&] { fclose(f); });",
                     "{ std::lock_guard<std::mutex> lk(s_mx); x = 1; } web_files.read(p, t, 9);",
                     "std::unique_lock<std::mutex> lk(s_mx); x = 1; lk.unlock(); web_resp_ok(r);",
                     f"for (;;) {{ {LOCK} if (x) {{ {UNLOCK} break; }} {UNLOCK} }}",
                     f"{LOCK} for (;;) {{ if (x) break; }} {UNLOCK}",
                     f"{HELD} std::unique_ptr<DIR, int (*)(DIR *)> d(opendir(p), closedir);",
                     "s_sockets.remove(fd); s_mic->open(1); web_files.remove(p);"):
            with self.subTest(body):
                self.assertEqual(self.faults(body), [])

    def test_wherever_a_lock_is_missing(self):
        """Each one of the web server is taken out once. Those of FOR_MORE_THAN_ACCESS are for what stays true between two
        accesses, which the host tests of these files check."""
        tried = 0
        for path in files():
            code = without_comments_and_strings(path.read_text())
            known = set(faults_in(code))
            holders = FOR_MORE_THAN_ACCESS.get(path.name, ())
            for lock in re.finditer(r"\bweb_plat_io_lock\(\);|\bconst (?:LockedFiles::)?Held \w+\([^;]*\);", code):
                if re.findall(r"^\w[^\n;]*?(\w+)\(", code[:lock.start()], re.M)[-1:][0] in holders:
                    continue
                without = code[:lock.start()] + " " * len(lock[0]) + code[lock.end():]
                with self.subTest(path.name, line=code.count("\n", 0, lock.start()) + 1):
                    self.assertNotEqual([fault for fault in faults_in(without) if fault not in known], [])
                tried += 1
        self.assertGreater(tried, 60)


if __name__ == "__main__":
    unittest.main()
