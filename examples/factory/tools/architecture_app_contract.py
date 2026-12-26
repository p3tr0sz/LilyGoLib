"""What check_architecture.py asks of an app beyond its includes: the contract in docs/next-step-sd-apps-and-memory.md.

An app is one object that is made when it opens and gone when it closes. So it keeps nothing in a static variable, has its
time, its tasks and its timers from the parts made for that, and a test closes it.

Limits: these are patterns, not a compiler. A changeable `static` that is made with arguments, as in `static Thing a(1);`,
looks like a function and is only found when its name starts with s_.
"""
import re
from pathlib import Path

NAMESPACE = re.compile(r"\bnamespace\s+([\w:]+)\s*\{")
NOT_A_VARIABLE = re.compile(r"\b(using|typedef|struct|class|enum|union|template|extern|friend|namespace|static_assert|return)\b")
STATIC = re.compile(r"\b(?:static|thread_local)\b")
NAME = re.compile(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$")

OWN_TASK = re.compile(r"\bstd::(?:thread|async|jthread)\b|\b(?:xTaskCreate\w*|pthread_create)\s*\(")
OWN_TIMER = re.compile(r"\blv_timer_create\w*\s*\(")
RESOURCE_LIST = re.compile(r"\bextern\s+const\s+app_resource_t\b")
A_CLOCK = re.compile(r"\w+_clock::now\b|(?<![\w.>])(?:std::|::)?(?:time|millis|micros|lv_tick_get|esp_timer_get_time|gettimeofday|"
                     r"clock_gettime)\s*\(")
# condition_variable::wait_for(lock, ...): with two arguments, unlike that of a future or of a StopSign.
TIMED_WAIT = re.compile(r"(?:\.|->)\s*wait_(?:for|until)\s*\(\s*\w+\s*,")
STEADY_WAIT = "core/time/steady_wait.h"


def without_templates(code):
    """Without template arguments: a parenthesis in std::function<void()> makes no function."""
    while True:
        shorter = re.sub(r"(?<=\w)<[^<>;{}]*>", "", code)
        if shorter == code:
            return code
        code = shorter


def is_changeable(declaration):
    """`declaration`: up to its first = or {, or the ; at its end."""
    if re.search(r"\bconst(expr|init)?\b", declaration) is None:
        return True
    pointer = declaration.rfind("*")        # static const char *next: the letters are constant, `next` is not
    return "constexpr" not in declaration and pointer >= 0 and "const" not in declaration[pointer:]


def variable_in(statement):
    """The name of the changeable variable that a statement declares, or None."""
    declaration = re.split(r"(?<![=!<>])=(?!=)|\{", without_templates(statement), maxsplit=1)[0]
    words = re.sub(r"^\s*#.*$", "", declaration, flags=re.M).strip()
    pointer_to_function = re.match(r"[\w:\s]+\(\s*\*\s*(const\b)?\s*(\w+)", words)
    if NOT_A_VARIABLE.search(words):
        return None
    if pointer_to_function:
        return None if pointer_to_function[1] or "constexpr" in words else pointer_to_function[2]
    before, parenthesis, _ = words.partition("(")
    name = NAME.search(before.strip())
    if not name or len(re.findall(r"\w+", before)) < 2 or parenthesis and not name[1].startswith("s_"):
        return None
    return name[1] if is_changeable(before) else None


def kind_of_block(head):
    """`head`: what stands before its {, from the end of the statement before."""
    if re.search(r"\bnamespace\b[^()]*$", head):
        return "namespace"
    return "function" if ")" in head and ("operator" in head or "=" not in head.split("(")[0]) else "other"


def file_level(code):
    """The statements outside every function and type; what is in a namespace counts as outside."""
    kept, blocks, head = "", [], 0
    for at, char in enumerate(code):
        is_outside = all(block == "namespace" for block in blocks)
        if char == "{":
            blocks.append(kind_of_block(code[head:at]))
        elif char == "}" and blocks:
            ended = blocks.pop()
            char = ";" if ended != "other" else ""      # no semicolon follows those
            is_outside = all(block == "namespace" for block in blocks)
        if is_outside:
            kept += ";" if blocks and blocks[-1] == "namespace" and char == "{" else char
        if char in "{;" or code[at] == "}":
            head = at + 1
    return kept.split(";")


def static_statements(code):
    """What follows each `static`, also in a function or a class."""
    for keyword in STATIC.finditer(code):
        yield code[keyword.start():].split(";", 1)[0]


def changeable_statics(code):
    found = {variable_in(statement) for statement in [*file_level(code), *static_statements(code)]}
    return sorted(name for name in found if name)


def check_timed_wait(name, code):
    """Everywhere but in tests: nobody sets the time while they run."""
    is_test = {"tests", "tools"}.intersection(Path(name).parts)
    if name != STEADY_WAIT and not is_test and TIMED_WAIT.search(code):
        yield f"wait-follows-the-time-of-day {name} use steady_wait() of {STEADY_WAIT}"


def check_app_file(name, code):
    """`name`: a file of an app, outside its tests."""
    for variable in changeable_statics(code):
        yield f"changeable-static {name} {variable}: it outlives the app, make it a member of an object of the app"
    if OWN_TASK.search(code):
        yield f"own-task {name} use BackgroundTask of services/background_task/"
    if OWN_TIMER.search(code):
        yield f"own-timer {name} use the timer of ui_kit/, which stops when its owner goes"
    if RESOURCE_LIST.search(code):
        yield f"resource-list {name} include the header that declares it"
    if Path(name).parts[2] in ("domain", "application") and A_CLOCK.search(code):
        yield f"reads-a-clock {name} let it be handed a Clock of core/time/clock.h"


def check_namespace(root, name, code):
    parts = Path(name).parts
    if not is_rewritten(root, parts[1]):
        return
    expected = parts[1].replace("-", "_")
    named = {space.split("::")[0] for space in NAMESPACE.findall(code)}
    # The shell uses what <id>_app.cpp declares, and the web server what a header in web/ does.
    may_be_outside = len(parts) == 3 or parts[2] == "web" and name.endswith(".h")
    if named - {expected} or not named and not may_be_outside:
        yield f"app-namespace {name} everything of this app is in namespace {expected}"


def is_rewritten(root, app):
    """Not an old app of which only parts are here already."""
    return any((Path(root) / "apps" / app).glob("*_app.cpp"))


def check_app_folder(root, app):
    """What an app must have as a whole; `app`: its folder below apps/."""
    folder = Path(root) / "apps" / app
    if not is_rewritten(root, app):
        return
    described = "".join(file.read_text() for file in sorted([*folder.glob("*_app.cpp"), *folder.glob("application/app_id.h")]))
    if f'"{app}"' not in described:
        yield f"app-id apps/{app} its folder is not named as its id"
    tests = "".join(file.read_text() for file in sorted((folder / "tests/lvgl").glob("*.*")))
    if (folder / "ui").is_dir() and "closes_properly" not in tests:
        yield f"never-closed-in-a-test apps/{app} needs closes_properly() of ui_kit/tests/lvgl/app_on_page.h in tests/lvgl/"
