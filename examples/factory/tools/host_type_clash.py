"""Finds types of the same name in different files of one host test (build_host_program.py).

C++ allows one type of a name per program, but nobody says so when there are two: the linker keeps the functions of
one of them for both, and the tests hang or fail at random. Neither the compiler nor the linker of macOS has a
warning for it. The compiler does write every type, its scope and its place into the debug information, so that is
read here: types in an unnamed namespace or in a function are known as such, and are free to have any name.
"""
import os
import re
import shutil
import subprocess
import sys

# The dwarfdump of other systems is a different program.
DUMP = shutil.which("llvm-dwarfdump") or (shutil.which("dwarfdump") if sys.platform == "darwin" else None)

TYPES = ("structure_type", "class_type", "union_type", "enumeration_type")
ENTRY = re.compile(rf"^0x[0-9a-f]+:( +)DW_TAG_(compile_unit|namespace|subprogram|{'|'.join(TYPES)})\n"
                   r"((?: +DW_AT_.*\n)*)", re.M)
ATTRIBUTE = re.compile(r'^ +DW_AT_(name|decl_file|decl_line|declaration)\s+\("?(.*?)"?\)$', re.M)


def types_in(dump):
    """{"ns::Name": "file:line"} of the types other files can see."""
    found, scopes = {}, []             # scopes: (depth, name) of what the entry is in; None: nobody else sees it
    for entry in ENTRY.finditer(dump):
        depth, tag = len(entry[1]), entry[2]
        while scopes and scopes[-1][0] >= depth:
            scopes.pop()
        inside = [name for _, name in scopes]
        if tag == "subprogram" or None in inside:
            scopes.append((depth, None))
            continue
        attributes = dict(ATTRIBUTE.findall(entry[3]))
        name = "" if tag == "compile_unit" else attributes.get("name")
        scopes.append((depth, name))
        if tag in TYPES and name and "declaration" not in attributes and "decl_file" in attributes:
            full_name = "::".join([*filter(None, inside), name])
            if not full_name.startswith("std::"):
                found[full_name] = f"{attributes['decl_file']}:{attributes.get('decl_line', '?')}"
    return found


def types_of(object_file):
    if not DUMP:
        return {}
    run = subprocess.run([DUMP, "--debug-info", str(object_file)], capture_output=True, text=True, errors="replace",
                         check=True)
    return types_in(run.stdout)


def clashes(types_of_objects):
    """One line per name that has several places."""
    places = {}
    for types in types_of_objects:
        for name, place in types.items():
            places.setdefault(name, set()).add(place)
    for name, seen in sorted(places.items()):
        real = {os.path.realpath(place) for place in seen} if len(seen) > 1 else seen     # a/../b.h is b.h
        if len(real) > 1:
            yield f"  {name}: {', '.join(sorted(real))}"
