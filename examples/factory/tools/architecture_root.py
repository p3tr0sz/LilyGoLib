"""The old root folder, examples/factory/ itself, for check_architecture.py: which files may be there.

architecture_root_files.txt names them, one in a line. A name alone is a file from before this rule, and is left as it is.
A name with a reason behind it came later: it may be there and keep static objects, but its functions and its name follow
the rules of new code. A file that is not in the list is refused.
"""
from pathlib import Path

LIST = "tools/architecture_root_files.txt"
WHERE_INSTEAD = ("the old folder takes no new files. A screen goes to apps/<id>/ui/, a web route to apps/<id>/web/, a widget to "
                 "ui_kit/, what drives a part to services/<context>/, logic without hardware to core/ or a service. If it can only "
                 f"be here, add a line with its name and the reason to {LIST}")


def root_files(text):
    """{file: reason}, with an empty reason for a file from before the rule."""
    lines = [line.split(None, 1) for line in text.splitlines() if line.strip() and not line.startswith("#")]
    return {words[0]: words[1].strip() if len(words) > 1 else "" for words in lines}


def check_place(name, listed):
    if name not in listed:
        yield f"new-root-file {name}: {WHERE_INSTEAD}"


def dead_names(root, listed):
    return {name for name in listed if not (Path(root) / name).is_file()}


def added_without_a_reason(listed, before):
    return {name for name, reason in listed.items() if not reason and name not in before}
