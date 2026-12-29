"""What check_architecture.py asks of an app beyond its includes: the contract in docs/next-step-sd-apps-and-memory.md.

An app is one object that is made when it opens and gone when it closes. So it keeps nothing in a static variable, has its
time and its timers from the parts made for that, and a test closes it. Its tasks: architecture_code_rules.py.

Limits: these are patterns, not a compiler. An object's own method with the name of a clock counts as that clock where it
is called with arguments and without its object: `time(3)`.
"""
import re
from pathlib import Path

from architecture_statics import changeable_statics
from cpp_text import end_of_block, without_comments, without_comments_and_strings, without_templates

NAMESPACE = re.compile(r"\bnamespace\b\s*([\w:]*)\s*\{")
# These ids cannot name a namespace: alarm() is a function of <unistd.h>.
NAMES_OF_THE_C_LIBRARY = {"alarm": "alarms"}
# What may be outside the namespace of an app: what it only declares of others, and what it hands to the web server.
OF_OTHERS = re.compile(r"^\s*#(?:.*\\\n)*.*$|\b(?:using|static_assert|extern|struct|class)\b[^{};]*;|"
                       r"\bLV_\w+_DECLARE\s*\([^)]*\)|\bconst\s+web_tool_t\s+\w+\s*=\s*\{[^{}]*\}|;", re.M)
OWN_TIMER = re.compile(r"\blv_timer_create\w*\s*\(")
OPENING_COMMENT = re.compile(r"\s*((?://[^\n]*\s*)+|/\*.*?\*/)", re.S)
RESOURCE_LIST = re.compile(r"\bextern\b[^;({]*\bapp_resource_t\b")
A_CLOCK = re.compile(r"\w+_clock::now\b|\bmilliseconds_since_start\b|"
                     r"(?<![\w.>:])(?:std::|::)?(?:time\s*\(\s*[^\s,)][^,)]*\)|clock\s*\(\s*\)|"        # the C functions have one argument and none
                     r"(?:millis|micros|lv_tick_get|xTaskGetTickCount|esp_timer_get_time|gettimeofday|clock_gettime)\s*\()")
HANDED_IN = re.compile(r"\bClock\b[\s&]+clock\b")        # clock() is that one then
A_TYPE_BEFORE = re.compile(r"(?<!\w)(?!(?:return|else|do|case|and|or|not)\s)\w+\s+$")       # so a method is declared
# condition_variable::wait_for(lock, ...): with two arguments, unlike that of a future or of a StopSign.
TIMED_WAIT = re.compile(r"(?:\.|->)\s*wait_(?:for|until)\s*\(\s*[^,;()]+(?:\(\))?\s*,|\bpthread_cond_timedwait\s*\(")
STEADY_WAIT = "core/time/steady_wait.h"


def check_timed_wait(name, code):
    """Everywhere but in tests: nobody sets the time while they run."""
    is_test = {"tests", "tools"}.intersection(Path(name).parts)
    if name != STEADY_WAIT and not is_test and TIMED_WAIT.search(without_templates(code)):
        yield f"wait-follows-the-time-of-day {name} use steady_wait() of {STEADY_WAIT}"


def reads_a_clock(code):
    if HANDED_IN.search(code):
        code = re.sub(r"\bclock\s*\(", "(", code)
    return any(not A_TYPE_BEFORE.search(code[:clock.start()]) for clock in A_CLOCK.finditer(code))


def check_app_file(name, code):
    """`name`: a file of an app, outside its tests."""
    for variable in changeable_statics(code):
        yield f"changeable-static {name} {variable}: it outlives the app, make it a member of an object of the app"
    if OWN_TIMER.search(code):
        yield f"own-timer {name} use the timer of ui_kit/, which stops when its owner goes"
    if RESOURCE_LIST.search(code):
        yield f"resource-list {name} include the header that declares it"
    if Path(name).parts[2] in ("domain", "application") and reads_a_clock(code):
        yield f"reads-a-clock {name} let it be handed a Clock of core/time/clock.h"


def outside_namespace(code, expected):
    """What a file has outside the namespace of its app and should not."""
    outside, at = "", 0
    for space in NAMESPACE.finditer(code):
        if space.start() >= at and space[1].split("::")[0] == expected:
            outside += code[at:space.start()]
            at = end_of_block(code, space.end() - 1)
    return OF_OTHERS.sub("", outside + code[at:]).strip()


def namespace_of(app):
    own = app.replace("-", "_")
    if own in NAMES_OF_THE_C_LIBRARY.values():
        return "of another name, this one belongs to another app: rename the folder"
    return NAMES_OF_THE_C_LIBRARY.get(app, own)


def check_namespace(root, name, code):
    parts = Path(name).parts
    if not is_rewritten(root, parts[1]):
        return
    expected = namespace_of(parts[1])
    outside = outside_namespace(code, expected)
    # The shell uses what <id>_app.cpp declares, and the web server what a header in web/ does.
    may_be_outside = len(parts) == 3 or parts[2] == "web" and name.endswith(".h")
    if NAMESPACE.search(outside) if may_be_outside else outside:
        yield f"app-namespace {name} everything of this app is in namespace {expected}"


def is_rewritten(root, app):
    """Not an old app of which only parts are here already."""
    return any((Path(root) / "apps" / app).glob("*_app.cpp"))


def check_app_folder(root, app):
    """What an app must have as a whole; `app`: its folder below apps/."""
    folder = Path(root) / "apps" / app
    if not is_rewritten(root, app):
        return
    for file in sorted(folder.glob("*_app.cpp")):
        opening = OPENING_COMMENT.match(file.read_text())
        if not opening or not re.search(r"\w", opening[1]):
            yield f"no-opening-comment apps/{app}/{file.name}: say in a comment before the first line of code what the app is for"
    descriptions = sorted([*folder.glob("*_app.cpp"), *folder.glob("application/app_id.h")])
    described = "".join(without_comments(file.read_text()) for file in descriptions)
    if f'"{app}"' not in described:
        yield f"app-id apps/{app} its folder is not named as its id"
    tests = "".join(without_comments_and_strings(file.read_text()) for file in sorted((folder / "tests/lvgl").glob("*.*")))
    if (folder / "ui").is_dir() and "closes_properly" not in tests:
        yield f"never-closed-in-a-test apps/{app} needs closes_properly() of ui_kit/tests/lvgl/app_on_page.h in tests/lvgl/"
