"""Finds the changeable static variables of a file, for check_architecture.py: those outside every function, and every
`static` one.

Limits: these are patterns, not a compiler. One that is made with arguments, as in `static Thing a(1);`, looks like a
function and is only found when its name starts with s_.
"""
import re

from cpp_text import end_of_block, without_templates

NOT_A_VARIABLE = re.compile(r"\b(using|typedef|struct|class|enum|union|template|extern|friend|namespace|static_assert|return|operator)\b")
STATIC = re.compile(r"\b(?:static|thread_local)\b")
NAME = re.compile(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$")
# const struct { ... } a, with what stands before it: [1] const, [2] struct
TYPE_AND_VARIABLE = re.compile(r"((?:\b(?:static|thread_local|inline|const|constexpr|typedef)\s+)*)"
                               r"(\b(?:struct|class|union|enum)\b[^(){};=]*)\{")
TYPE_BY_KEYWORD = re.compile(r"\b(?:struct|union|enum)\s+(?=\w+[\s*&]+(?!final\b)\w+\s*[;=\[{])")


def with_named_types(code):
    """`static struct State { int a; } state;` as `struct State { int a; }; static Type_ state;`, so that the variable
    looks like any other, and `static struct tm now;` as `static tm now;`."""
    code = TYPE_BY_KEYWORD.sub("", code)
    at = 0
    while head := TYPE_AND_VARIABLE.search(code, at):
        end = end_of_block(code, head.end() - 1)
        variable = code[end:].split(";", 1)[0]
        if variable.strip():
            body = f"{head[2]}{code[head.end() - 1:end]};{head[1]} Type_"
            code = code[:head.start()] + body + code[end:]
        at = head.start() + 1
    return code


def is_changeable(declaration):
    """`declaration`: up to its first = or {, or the ; at its end."""
    if re.search(r"\bconst(expr)?\b", declaration) is None:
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
    kept, blocks, head = [], [], 0          # head: behind the last { } or ;
    for mark in re.finditer(r"[{};]", code):
        char, before = mark[0], code[head:mark.start()]
        is_outside = all(block == "namespace" for block in blocks)
        if is_outside:
            kept.append(before)
        if char == "{":
            blocks.append(kind_of_block(before))
        elif char == "}" and blocks:
            ended = blocks.pop()
            char = ";" if ended != "other" else ""      # no semicolon follows those
            is_outside = all(block == "namespace" for block in blocks)
        if is_outside:
            kept.append(";" if blocks and blocks[-1] == "namespace" and char == "{" else char)
        head = mark.end()
    return "".join([*kept, code[head:]]).split(";")


def static_statements(code):
    """What follows each `static`, also in a function or a class."""
    for keyword in STATIC.finditer(code):
        yield code[keyword.start():].split(";", 1)[0]


def changeable_statics(code):
    code = with_named_types(code)
    found = {variable_in(statement) for statement in [*file_level(code), *static_statements(code)]}
    return sorted(name for name in found if name)
