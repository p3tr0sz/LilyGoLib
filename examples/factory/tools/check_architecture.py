#!/usr/bin/env python3
"""Checks the structure rules of docs/next-step-sd-apps-and-memory.md ("Must-have").

    tools/check_architecture.py                    check the working tree
    tools/check_architecture.py --against dev      also: no exception that ref did not have
    tools/check_architecture.py --write-exceptions rewrite the exceptions file from today's findings

Every finding is one line, "<rule> <file> <detail>". Findings that existed when the rules were
introduced are listed in architecture_exceptions.txt. That list may only get shorter: an entry
that no longer matches a finding must be removed, and --against refuses new entries.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

import architecture_app_contract as contract
from architecture_layers import ALLOWED, classify_include, including_layer, layer_of
from cpp_text import A_TEST, without_comments_and_strings

ROOT = Path(__file__).resolve().parent.parent
EXCEPTIONS = ROOT / "tools" / "architecture_exceptions.txt"

FIRMWARE_SUFFIXES = {".cpp", ".c", ".h", ".hpp", ".ino"}
SIZED_SUFFIXES = FIRMWARE_SUFFIXES | {".py", ".mjs", ".js", ".sh"}
SKIPPED = ("berry/", "src/", "images/", "sdcard/", "factory.ino.cpp")   # third party, generated pictures
GENERATED = {"word_list.c", "web_rescue.h", "web/js/qr.js"}

MAX_FILE_LINES = 400
MAX_FUNCTION_LINES = 60
VAGUE_NAMES = {"utils", "util", "helpers", "helper", "common", "manager", "misc"}

INCLUDE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', re.M)
NOT_A_FUNCTION = re.compile(r"\b(namespace|class|struct|union|enum|extern)\b[^()]*$")
MANUAL_MEMORY = re.compile(r"\b(malloc|calloc|realloc|free|lv_malloc|lv_free)\s*\(|\bnew\s+[A-Za-z_(]|\bdelete\s+[A-Za-z_*\[]")
LEAVES_BY_ITSELF = re.compile(r"\b(menu_show|ui_launch_app)\s*\(")
NEEDS_THE_WATCH = {"esp", "sim", "hal"}      # folders of a service that no host test builds
# What LVGL still does with a page after its app is destroyed (core/app/app_instance.h, "Closing").
CALLED_AFTER_THE_END = re.compile(r"\b(LV_EVENT_DELETE|LV_EVENT_ALL|lv_obj_null_on_delete|lv_anim_set_deleted_cb)\b")
ADDS_A_CALLBACK = re.compile(r"\blv_obj_add_event_cb\s*\(")
# What may stand in an event filter and names no event. A filter of only this is LV_EVENT_ALL.
NAMES_NO_EVENT = re.compile(r"\b(?:static_cast|lv_event_code_t|LV_EVENT_PREPROCESS|0[xX0uU]*)\b|\W")

# With LVGL 9.6 both read the widget they are asked about, also a deleted one.
READS_A_DELETED_WIDGET = re.compile(r"\b(lv_obj_is_valid|lv_obj_is_in_widget_tree)\b")


def without_disabled_lines(code):
    """Without what is behind #if 0; an #else of it counts."""
    lines, depth = [], 0               # depth: how many #if are open since the #if 0, with it
    for line in code.splitlines():
        directive = re.match(r"\s*#\s*(if|else|elif|endif)", line)
        if not depth:
            depth = 1 if re.match(r"\s*#\s*if\s+(0|false)\s*$", line) else 0
            lines.append(line)
        elif directive:
            depth += {"if": 1, "endif": -1}.get(directive[1], 0)
            if depth == 1 and directive[1] in ("else", "elif"):
                depth = 0
    return "\n".join(lines)


def source_files():
    for path in sorted(ROOT.rglob("*")):
        name = path.relative_to(ROOT).as_posix()
        if path.suffix in SIZED_SUFFIXES and path.is_file() and not name.startswith(SKIPPED):
            yield name, path.read_text(encoding="utf-8", errors="replace")


def check_size(name, text):
    if name not in GENERATED and text.count("\n") > MAX_FILE_LINES:
        yield f"file-too-long {name} over {MAX_FILE_LINES} lines"


def check_name(name):
    words = set(re.split(r"[_\-.]", Path(name).stem.lower()))
    for word in sorted(words & VAGUE_NAMES):
        yield f"vague-name {name} {word}"


def check_includes(name, text):
    layer = including_layer(ROOT, name)
    for quote, header in INCLUDE.findall(text):
        kind = classify_include(ROOT, name, header, quote)
        if not ALLOWED[layer.kind](layer, kind):
            yield f"forbidden-include {name} {header}"


def function_lengths(code):
    """(first line, lines) of every function body: the outermost braces that follow a ')'."""
    depth_kinds, head_start, body_start = [], 0, 0
    for at, char in enumerate(code):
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


def findings():
    for name, text in source_files():
        yield from check_size(name, text)
        if Path(name).suffix not in FIRMWARE_SUFFIXES:
            continue
        yield from check_includes(name, text)
        code = without_comments_and_strings(text)
        yield from check_lvgl(name, code)
        yield from contract.check_timed_wait(name, code)
        layer = layer_of(name)
        if layer.kind == "legacy":
            continue
        yield from check_name(name)
        yield from check_has_test(name)
        yield from check_functions(name, code)
        if layer.app and layer.kind not in ("app_tests", "app_tests/lvgl"):
            yield from check_app_code(name, code)
            yield from contract.check_app_file(name, code)
            yield from contract.check_namespace(ROOT, name, code)
    for app in sorted(folder.name for folder in (ROOT / "apps").glob("*") if folder.is_dir()):
        yield from contract.check_app_folder(ROOT, app)


def entries(text):
    return {line for line in text.splitlines() if line and not line.startswith("#")}


def exceptions_at(ref):
    path = f"{ref}:./{EXCEPTIONS.relative_to(ROOT).as_posix()}"
    shown = subprocess.run(["git", "show", path], cwd=ROOT, capture_output=True, text=True)
    return entries(shown.stdout) if shown.returncode == 0 else None


def write_exceptions(found):
    header = ("# Structure findings that existed when the rules were introduced (check_architecture.py).\n"
              "# This list may only get shorter: remove a line when its finding is gone, never add one.\n")
    EXCEPTIONS.write_text(header + "".join(f"{line}\n" for line in sorted(found)))


def report(title, lines):
    if lines:
        print(f"{title}:")
        for line in sorted(lines):
            print(f"  {line}")
    return len(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--against", metavar="REF")
    parser.add_argument("--write-exceptions", action="store_true")
    options = parser.parse_args()

    found = set(findings())
    if options.write_exceptions:
        write_exceptions(found)
    known = entries(EXCEPTIONS.read_text())

    problems = report("Not allowed", found - known)
    problems += report("No longer needed in architecture_exceptions.txt, remove", known - found)
    before = exceptions_at(options.against) if options.against else None
    if before is not None:
        problems += report(f"Exceptions added since {options.against}", known - before)
    print(f"architecture: {'FAILED' if problems else 'ok'}, {len(known)} known exceptions left")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
