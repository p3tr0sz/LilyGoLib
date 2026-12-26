"""Finds types of the same name in different files of one host test (build_host_program.py).

C++ allows one type of a name per program, but nobody says so when there are two: the linker keeps the functions of
one of them for both, and the tests hang or fail at random. Neither the compiler nor the linker of macOS has a
warning for it. The compiler does write every type, its scope and its place into the debug information, so that is
read here: types in an unnamed namespace or in a function are known as such, and are free to have any name.

Not found, though the linker mixes them up as well: two inline functions or variables of one name, two specialisations
of a template of std::, a typedef of an unnamed struct that is only used in containers, and one header whose macros give a
type another content in each file.
"""
import os
import re
import shutil
import subprocess
import sys

# The dwarfdump of other systems is a different program.
DUMP = shutil.which("llvm-dwarfdump") or (shutil.which("dwarfdump") if sys.platform == "darwin" else None)

TYPES = ("structure_type", "class_type", "union_type", "enumeration_type")
ENTRY = re.compile(rf"^(0x[0-9a-f]+):( +)DW_TAG_(compile_unit|namespace|subprogram|typedef|{'|'.join(TYPES)})\n"
                   r"((?: +DW_AT_.*\n)*)", re.M)
ATTRIBUTE = re.compile(r'^ +DW_AT_(name|decl_file|decl_line|declaration|type)\s+\("?(.*?)"?\)$', re.M)


def names_from_typedefs(entries):
    """{address of a type: name}. typedef struct { ... } Name;  the struct has no name of its own, but the linker uses
    this one. The value_type of a container of them is none: every container has one."""
    names, namespaces = {}, []         # namespaces: (depth, name) of those the entry is in
    for _, depth, tag, attributes in entries:
        while namespaces and namespaces[-1][0] >= depth:
            namespaces.pop()
        if tag == "namespace":
            namespaces.append((depth, attributes.get("name")))
        elif tag == "typedef" and "type" in attributes and "std" not in (name for _, name in namespaces):
            names.setdefault(attributes["type"].split()[0], attributes["name"])
    return names


def types_in(dump):
    """{"ns::Name": "file:line"} of the types other files can see."""
    entries = [(entry[1], len(entry[2]), entry[3], dict(ATTRIBUTE.findall(entry[4]))) for entry in ENTRY.finditer(dump)]
    typedefs = names_from_typedefs(entries)
    found, scopes = {}, []             # scopes: (depth, name) of what the entry is in; None: nobody else sees it
    for address, depth, tag, attributes in entries:
        while scopes and scopes[-1][0] >= depth:
            scopes.pop()
        inside = [name for _, name in scopes]
        if tag == "subprogram" or None in inside:
            scopes.append((depth, None))
            continue
        place = f"{attributes.get('decl_file')}:{attributes.get('decl_line', '?')}"
        name = "" if tag == "compile_unit" else attributes.get("name")
        if tag in TYPES and not name:
            name = typedefs.get(address)
            if not name:
                scopes.append((depth, f"(unnamed at {place})"))
                continue
        scopes.append((depth, name))
        if tag in TYPES and "declaration" not in attributes and "decl_file" in attributes:
            full_name = "::".join([*filter(None, inside), name])
            if not full_name.startswith("std::"):
                found[full_name] = place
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
