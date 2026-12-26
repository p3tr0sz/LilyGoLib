"""What the tools here see of C++ without compiling it."""
import re

# A number comes first, or the separators of two numbers would look like a character between them.
NUMBER_COMMENT_OR_STRING = re.compile(r"\b(?P<number>\d[\w.]*(?:'\w+)+)|"
                                      r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
A_TEST = re.compile(r"^[ \t]*TEST\(\s*(\w+)\s*\)", re.M)       # of host_test.h


def without_comments_and_strings(text):
    """The code only, with every line still at its own number."""
    return NUMBER_COMMENT_OR_STRING.sub(lambda m: m["number"] or re.sub(r"[^\n]", " ", m.group()), text)


def without_comments(text):
    """The same with its strings."""
    return NUMBER_COMMENT_OR_STRING.sub(lambda m: re.sub(r"[^\n]", " ", m[0]) if m[0].startswith("/") else m[0], text)


def without_templates(code):
    """Without template arguments: a parenthesis in std::function<void()> makes no function."""
    while True:
        shorter = re.sub(r"(?<=\w)<[^<>;{}]*>", "", code)
        if shorter == code:
            return code
        code = shorter


def end_of_block(code, start):
    """Behind the } that belongs to the { at `start`."""
    depth = 0
    for at in range(start, len(code)):
        depth += {"{": 1, "}": -1}.get(code[at], 0)
        if depth == 0:
            return at + 1
    return len(code)


def test_names(text):
    """Of every TEST(), also of one that an #if leaves out."""
    return A_TEST.findall(without_comments_and_strings(text)) if "TEST(" in text else []
