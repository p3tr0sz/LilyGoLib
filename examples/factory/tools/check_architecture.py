#!/usr/bin/env python3
"""Checks the structure rules of docs/next-step-sd-apps-and-memory.md ("Must-have").

    tools/check_architecture.py                    check the working tree
    tools/check_architecture.py --against dev      also: no exception added or made larger since this branch left dev
    tools/check_architecture.py --write-exceptions take out the exceptions that are not needed and lower the sizes

Every finding is one line, "<rule> <file> <detail>: <what to do instead>". Findings that existed when
the rules were introduced are listed in architecture_exceptions.txt. That list may only get shorter: an
entry that no longer matches a finding must be removed, and --against refuses new entries. The files of
the old root folder are listed in architecture_root_files.txt.
"""
import argparse
import re
import sys
from pathlib import Path

import architecture_app_contract as contract
import architecture_code_rules as code_rules
import architecture_root as old_root
from architecture_code_rules import NEEDS_THE_WATCH
from architecture_known import MAX_FILE_LINES, Known, branch_point, brought_down, shorter_files, text_at
from architecture_layers import ALLOWED, classify_include, including_layer, layer_of, what_instead
from architecture_statics import changeable_statics
from cpp_text import A_TEST, without_comments_and_strings, without_disabled_lines

ROOT = Path(__file__).resolve().parent.parent
EXCEPTIONS = ROOT / "tools" / "architecture_exceptions.txt"
ROOT_FILES = ROOT / old_root.LIST

FIRMWARE_SUFFIXES = {".cpp", ".c", ".h", ".hpp", ".ino"}
SIZED_SUFFIXES = FIRMWARE_SUFFIXES | {".py", ".mjs", ".js", ".sh"}
SKIPPED = ("berry/", "src/", "images/", "sdcard/", "factory.ino.cpp")   # third party, generated pictures
GENERATED = {"word_list.c", "web_rescue.h", "web/js/qr.js"}

MAX_FUNCTION_LINES = 60
VAGUE_NAMES = {"utils", "util", "helpers", "helper", "common", "manager", "misc"}

INCLUDE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', re.M)
NOT_A_FUNCTION = re.compile(r"\b(namespace|class|struct|union|enum|extern)\b[^()]*$")
MANUAL_MEMORY = re.compile(r"\b(malloc|calloc|realloc|free|lv_malloc|lv_free)\s*\(|\bnew\s+[A-Za-z_(]|\bdelete\s+[A-Za-z_*\[]")
LEAVES_BY_ITSELF = re.compile(r"\b(menu_show|ui_launch_app)\s*\(")
# What LVGL still does with a page after its app is destroyed (core/app/app_instance.h, "Closing").
CALLED_AFTER_THE_END = re.compile(r"\b(LV_EVENT_DELETE|LV_EVENT_ALL|lv_obj_null_on_delete|lv_anim_set_deleted_cb)\b")
ADDS_A_CALLBACK = re.compile(r"\blv_obj_add_event_cb\s*\(")
# What may stand in an event filter and names no event. A filter of only this is LV_EVENT_ALL.
NAMES_NO_EVENT = re.compile(r"\b(?:static_cast|lv_event_code_t|LV_EVENT_PREPROCESS|0[xX0uU]*)\b|\W")

# With LVGL 9.6 both read the widget they are asked about, also a deleted one.
READS_A_DELETED_WIDGET = re.compile(r"\b(lv_obj_is_valid|lv_obj_is_in_widget_tree)\b")


def source_files():
    for path in sorted(ROOT.rglob("*")):
        name = path.relative_to(ROOT).as_posix()
        if path.suffix in SIZED_SUFFIXES and path.is_file() and not name.startswith(SKIPPED):
            yield name, path.read_text(encoding="utf-8", errors="replace")


def check_size(name, text, known):
    if name in GENERATED or (lines := text.count("\n")) <= known.limit(name):
        return
    if name in known.sizes:
        what_to_do = "put what is new into a file of its own, or take out as many lines as you add"
    else:
        what_to_do = f"split it, also if it was moved here: only old files in their old place may be over {MAX_FILE_LINES}"
    yield f"file-too-long {name}: {lines} lines, may have {known.limit(name)}; {what_to_do}"


def check_name(name):
    words = set(re.split(r"[_\-.]", Path(name).stem.lower()))
    for word in sorted(words & VAGUE_NAMES):
        yield f"vague-name {name} {word}"


def check_includes(name, text):
    layer = including_layer(ROOT, name)
    for quote, header in INCLUDE.findall(text):
        kind = classify_include(ROOT, name, header, quote)
        of_a_test = "tests" in Path(kind.path or "").parts and not code_rules.is_test(name)
        if of_a_test or not ALLOWED[layer.kind](layer, kind):
            yield f"forbidden-include {name} {header}{what_instead(kind)}"


def function_lengths(code):
    """(first line, lines) of every function body: the outermost braces that follow a ')'."""
    depth_kinds, head_start, body_start = [], 0, 0
    for mark in re.finditer(r"[{};]", code):
        char, at = mark[0], mark.start()
        if char == "{":
            head = code[head_start:at]
            in_function = "function" in depth_kinds
            starts_function = ")" in head and "=" not in head.split("(")[0] and not NOT_A_FUNCTION.search(head)
            if not in_function and starts_function:
                body_start = at
                depth_kinds.append("function")
            else:
                depth_kinds.append("block")
            head_start = at + 1
        elif char == "}" and depth_kinds:
            if depth_kinds.pop() == "function":
                yield code.count("\n", 0, body_start) + 1, code.count("\n", body_start, at) + 1
            head_start = at + 1
        elif char == ";":
            head_start = at + 1


def check_functions(name, code):
    for line, length in function_lengths(code):
        if length > MAX_FUNCTION_LINES:
            yield f"function-too-long {name} line {line}: {length} lines"


def event_filters(code):
    """The third argument of every lv_obj_add_event_cb()."""
    for call in ADDS_A_CALLBACK.finditer(code):
        arguments, depth = [""], 0
        for char in code[call.end():]:
            depth += (char in "([{") - (char in ")]}")
            if depth < 0:
                break
            if char == "," and depth == 0:
                arguments.append("")
            else:
                arguments[-1] += char
        yield from arguments[2:3]


def check_app_code(name, code):
    if MANUAL_MEMORY.search(code):
        yield f"manual-memory {name} malloc/free/new/delete in an app"
    if LEAVES_BY_ITSELF.search(code):
        yield f"app-drives-shell {name} opening and closing belongs to the shell"
    late = set(CALLED_AFTER_THE_END.findall(code))
    late.update("LV_EVENT_ALL" for events in event_filters(code) if not NAMES_NO_EVENT.sub("", events))
    for word in sorted(late):
        yield (f"called-after-the-end {name} {word}: the page is deleted after the app is destroyed, so this would "
               "use a destroyed app; register for the single events the app needs, and clean up in the destructor")


def check_has_test(name):
    """name.cpp needs tests/name_test.cpp with a TEST(): the name is easy to look for, and says what to write.

    Whether it runs, or a macro leaves it out, is seen when it should: run_tests in test_folder.sh.
    """
    parts = Path(name).parts
    in_layer = layer_of(name).kind in ("core", "app_domain", "app_application")
    in_service = layer_of(name).kind == "services" and not NEEDS_THE_WATCH.intersection(parts)
    if not (in_layer or in_service) or Path(name).suffix != ".cpp":
        return
    test = Path(*parts[:min(2, len(parts) - 1)], "tests", f"{Path(name).stem}_test.cpp")
    code = without_comments_and_strings((ROOT / test).read_text()) if (ROOT / test).is_file() else ""
    if not A_TEST.search(without_disabled_lines(code)):
        yield f"untested {name} needs {test.as_posix()} with a TEST()"


def check_lvgl(name, code):
    for word in sorted(set(READS_A_DELETED_WIDGET.findall(code))):
        yield f"reads-a-deleted-widget {name} {word}: ask ui_exists() of ui_kit/widget_life.h"


def check_old_file(name, code, listed):
    """A file of the old root folder. One from before the rule, which is in the list without a reason, is left as it is."""
    if listed.get(name) == "":
        return
    yield from old_root.check_place(name, listed)
    yield from check_name(name)
    yield from check_functions(name, code)
    if name not in listed:
        for variable in changeable_statics(code):
            yield f"changeable-static {name} {variable}: make it a member of an object that whoever uses it owns"


def findings(known, listed):
    """`known`: the exceptions, for how long a file may be. `listed`: the files of the old root folder."""
    for name, text in source_files():
        yield from check_size(name, text, known)
        if Path(name).suffix not in FIRMWARE_SUFFIXES:
            continue
        yield from check_includes(name, text)
        code = without_comments_and_strings(text)
        yield from check_lvgl(name, code)
        yield from contract.check_timed_wait(name, code)
        yield from code_rules.check_tasks(name, code)
        yield from code_rules.check_sensor_driver(name, code)
        yield from code_rules.check_test_file(name, code)
        layer = layer_of(name)
        if layer.kind == "legacy":
            yield from check_old_file(name, code, listed)
        if layer.kind in ("legacy", "tools"):
            continue
        yield from code_rules.check_declared_functions(name, text)
        yield from code_rules.check_clock(name, code)
        yield from code_rules.check_wiring(name, code)
        yield from check_name(name)
        yield from check_has_test(name)
        yield from check_functions(name, code)
        if layer.app and layer.kind not in ("app_tests", "app_tests/lvgl"):
            yield from check_app_code(name, code)
            yield from contract.check_app_file(name, code)
            yield from contract.check_namespace(ROOT, name, code)
    for app in sorted(folder.name for folder in (ROOT / "apps").glob("*") if folder.is_dir()):
        yield from contract.check_app_folder(ROOT, app)


def report(title, lines):
    if lines:
        print(f"{title}:")
        for line in sorted(lines):
            print(f"  {line}")
    return len(lines)


def compare(ref, known, listed):
    """What is new in the two lists since this branch left `ref`; how many problems that makes."""
    base = branch_point(ref, EXCEPTIONS.parent)
    before, files_before = text_at(base, EXCEPTIONS), text_at(base, ROOT_FILES)
    if before is None:
        raise SystemExit(f"architecture: FAILED, where this branch left {ref!r} there was no {EXCEPTIONS.name} to compare with")
    problems = report(f"Exceptions added or made larger since this branch left {ref}", known.added_since(Known(before)))
    if files_before is None:
        print(f"{ROOT_FILES.name} is not compared: it did not exist where this branch left {ref}")
        return problems
    without_reason = old_root.without_a_reason_since(listed, old_root.root_files(files_before))
    return problems + report(f"Without a reason in {ROOT_FILES.name} since this branch left {ref}, "
                             "say behind the name why it has to be there", without_reason)


def say_what_got_shorter(known):
    shorter = shorter_files(ROOT, known)
    if shorter:
        lines = sum(known.sizes[name] - count for name, count in shorter.items())
        print(f"{len(shorter)} long files have {lines} lines less than their entries: --write-exceptions takes that over")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--against", metavar="REF")
    parser.add_argument("--write-exceptions", action="store_true")
    options = parser.parse_args()

    known, listed = Known(EXCEPTIONS.read_text()), old_root.root_files(ROOT_FILES.read_text())
    found = set(findings(known, listed))
    if options.write_exceptions:
        EXCEPTIONS.write_text(brought_down(EXCEPTIONS.read_text(), ROOT, found))
        known = Known(EXCEPTIONS.read_text())

    problems = report("Not allowed", known.not_allowed(found))
    problems += report(f"No longer needed in {EXCEPTIONS.name}, remove", known.dead(ROOT, found))
    problems += report(f"No longer there, remove from {ROOT_FILES.name}", old_root.dead_names(ROOT, listed))
    problems += report(f"Twice in {ROOT_FILES.name}, keep one line", old_root.named_twice(ROOT_FILES.read_text()))
    problems += compare(options.against, known, listed) if options.against is not None else 0
    say_what_got_shorter(known)
    print(f"architecture: {'FAILED' if problems else 'ok'}, {len(known)} known exceptions left")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
