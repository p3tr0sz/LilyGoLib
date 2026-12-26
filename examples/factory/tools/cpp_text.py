"""What the tools here see of C++ without compiling it."""
import re

# A number comes first, or the separators of two numbers would look like a character between them.
NUMBER_COMMENT_OR_STRING = re.compile(r"\b(?P<number>\d[\w.]*(?:'\w+)+)|"
                                      r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
A_TEST = re.compile(r"^[ \t]*TEST\(\s*(\w+)\s*\)", re.M)       # of host_test.h


def without_comments_and_strings(text):
    """The code only, with every line still at its own number."""
    return NUMBER_COMMENT_OR_STRING.sub(lambda m: m["number"] or re.sub(r"[^\n]", " ", m.group()), text)


def test_names(text):
    """Of every TEST(), also of one that an #if leaves out."""
    return A_TEST.findall(without_comments_and_strings(text)) if "TEST(" in text else []
