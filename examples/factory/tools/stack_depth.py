#!/usr/bin/env python3
"""Worst-case stack use of a function and everything it calls, read from the firmware ELF.

A task's stack is internal RAM, so it should be no larger than the task needs. The watch can
report how much of a stack was never used (GET /api/monitor, "tasks"), but only for the paths
that actually ran. This tool reads the other side from the build: it disassembles the ELF, takes
each function's frame size from its `entry a1, <bytes>` instruction and follows every call
whose target the code names, the precompiled Arduino and ESP-IDF libraries included, to find the
deepest chain. That covers plain calls and the long calls the compiler makes through a literal
(`l32r a8, <literal>` then `callx8 a8`): the literal is read from the ELF.

What it cannot see is reported, not hidden:
  - indirect calls (function pointers, virtual calls, std::function): the callee is unknown, so
    the real depth can be larger. Each function on the deepest chain that makes one is marked,
    and the total over everything reachable is printed;
  - recursion: a cycle is counted once;
  - functions with no `entry` (assembly) or that move the stack pointer themselves (alloca).
Interrupts and the FreeRTOS context save land on the same stack: leave about 1.5 KB on top.

Calls that end the firmware (abort, a failed assert, a C++ throw: exceptions are off, so a throw
aborts) are not followed, since the stack no longer matters once one is reached. --fatal follows
them too.

So read the result as "at least this much, plus what the marked calls reach", and size a stack
from it together with the watch's own high-water mark.

Usage: stack_depth.py <function> [<function> ...] [--elf firmware.elf] [--objdump path] [--chains N] [--fatal]
  <function> is matched against the readable name: exact, or as "name(" prefix, or as a substring
  when nothing else matches. A name that matches several functions lists them all.

Example: stack_depth.py wifi_task hid_task loopTask
"""
import argparse
import re
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve()
DEFAULT_ELF = HERE.parents[4] / "LilyGoLib-PlatformIO/.pio/build/twatch_ultra/firmware.elf"
DEFAULT_OBJDUMP = Path.home() / ".platformio/packages/toolchain-xtensa-esp32s3/bin/xtensa-esp32s3-elf-objdump"

# Functions that never return to their caller: reaching one ends the firmware.
FATAL = re.compile(r"^(abort|__assert_func|panic_abort|esp_system_abort|__cxa_throw|__cxa_rethrow|__cxa_bad_\w+|"
                   r"__cxa_pure_virtual|std::terminate\(\)|std::__throw_\w+\(.*|_Unwind_\w+|_esp_error_check_failed\w*)$")
FUNCTION = re.compile(r"^([0-9a-f]{8}) <(.+)>:$")
INSTRUCTION = re.compile(r"^\s*([0-9a-f]+):\t(\S+)\s*(.*)$")
TARGET = re.compile(r"^([0-9a-f]+) <")


class Image:
    """The loaded bytes of an ELF32 little-endian file, read by address."""

    def __init__(self, path):
        self.data = Path(path).read_bytes()
        shoff, = struct.unpack_from("<I", self.data, 0x20)
        shentsize, shnum = struct.unpack_from("<HH", self.data, 0x2E)
        self.sections = []      # (address, size, file offset) of sections with bytes in the file
        for i in range(shnum):
            _, kind, _, address, offset, size = struct.unpack_from("<IIIIII", self.data, shoff + i * shentsize)
            if kind == 1 and address and size:      # SHT_PROGBITS
                self.sections.append((address, size, offset))

    def word(self, address):
        """The 32-bit value stored at address, or None when the file holds no bytes for it."""
        for start, size, offset in self.sections:
            if start <= address and address + 4 <= start + size:
                return struct.unpack_from("<I", self.data, offset + address - start)[0]
        return None


class Function:
    __slots__ = ("address", "name", "frame", "has_entry", "moves_sp", "calls", "long_calls", "indirect")

    def __init__(self, address, name):
        self.address = address
        self.name = name
        self.frame = 0
        self.has_entry = False
        self.moves_sp = False       # alloca or a variable-length array
        self.calls = set()          # addresses called, directly or through a literal
        self.long_calls = []        # the targets of the calls made through a literal
        self.indirect = 0           # callx* through a register the code computed: callee unknown


def parse(lines, image):
    """address -> Function, from `objdump -d -C` output."""
    functions = {}
    current = None
    loaded = {}     # register -> the literal an l32r last put there, until something else writes it
    for line in lines:
        m = FUNCTION.match(line)
        if m:
            current = Function(int(m.group(1), 16), m.group(2))
            functions[current.address] = current
            loaded = {}
            continue
        if current is None:
            continue
        m = INSTRUCTION.match(line)
        if not m:
            continue
        mnemonic, operands = m.group(2), m.group(3)
        if mnemonic == "entry":
            current.has_entry = True
            current.frame = int(operands.split(",")[1], 0)
        elif mnemonic in ("call0", "call4", "call8", "call12"):
            t = TARGET.match(operands)
            if t:
                current.calls.add(int(t.group(1), 16))
        elif mnemonic in ("callx0", "callx4", "callx8", "callx12"):
            target = loaded.get(operands.strip())
            if target is None:
                current.indirect += 1
            else:
                current.calls.add(target)       # a long call: resolve_calls checks it is a function
                current.long_calls.append(target)
        elif mnemonic == "movsp":
            current.moves_sp = True
        elif mnemonic in ("j", "j.l"):
            # A jump to the start of another function is a tail call (resolve_calls drops the rest).
            t = TARGET.match(operands)
            if t and int(t.group(1), 16) != current.address:
                current.calls.add(int(t.group(1), 16))
        if mnemonic == "l32r":
            register, literal = [x.strip() for x in operands.split(",", 1)]
            t = TARGET.match(literal)
            loaded[register] = image.word(int(t.group(1), 16)) if t else None
        elif mnemonic.startswith("call"):
            loaded = {}                         # the callee is free to change a8-a15 (and a0-a7 for call0)
        else:
            loaded.pop(operands.split(",", 1)[0].strip(), None)
    return functions


def resolve_calls(functions, follow_fatal):
    """Keep only targets that are the start of a function: drops jumps inside a function."""
    for f in functions.values():
        if not follow_fatal and FATAL.match(f.name):
            f.calls, f.long_calls, f.indirect = set(), [], 0
            continue
        f.indirect += sum(1 for a in f.long_calls if a not in functions)    # a pointer to data, not code
        f.calls = {a for a in f.calls if a in functions}


def find(functions, wanted):
    exact = [f for f in functions.values() if f.name == wanted]
    if exact:
        return exact
    prefix = [f for f in functions.values() if f.name.startswith(wanted + "(")]
    if prefix:
        return prefix
    return [f for f in functions.values() if wanted in f.name]


def deepest(functions, root):
    """(depth in bytes, chain of Functions, addresses on a cycle) from root down, memoised."""
    depth = {}      # address -> bytes including the function's own frame
    below = {}      # address -> the callee on the deepest chain, or None
    recursive = set()
    on_path = set()
    stack = [(root.address, iter(sorted(root.calls)))]
    on_path.add(root.address)
    while stack:
        address, callees = stack[-1]
        pushed = False
        for callee in callees:
            if callee in depth:
                continue
            if callee in on_path:
                recursive.add(callee)
                continue
            on_path.add(callee)
            stack.append((callee, iter(sorted(functions[callee].calls))))
            pushed = True
            break
        if pushed:
            continue
        stack.pop()
        on_path.discard(address)
        f = functions[address]
        best, best_callee = 0, None
        for callee in f.calls:
            d = depth.get(callee, 0)
            if d > best:
                best, best_callee = d, callee
        depth[address] = f.frame + best
        below[address] = best_callee
    chain = []
    address = root.address
    while address is not None:
        chain.append(functions[address])
        address = below[address]
    return depth[root.address], chain, recursive, depth


def report(functions, root, chains):
    total, chain, recursive, depth = deepest(functions, root)
    reachable = [functions[a] for a in depth]
    indirect = sum(f.indirect for f in reachable)
    print(f"{root.name}  @ {root.address:08x}")
    print(f"  deepest known chain: {total} bytes over {len(chain)} frames"
          f" ({len(reachable)} functions reachable)")
    for f in chain:
        notes = []
        if f.indirect:
            notes.append(f"{f.indirect} indirect call{'s' if f.indirect > 1 else ''}")
        if not f.has_entry:
            notes.append("no entry: frame unknown")
        if f.moves_sp:
            notes.append("moves the stack pointer")
        if f.address in recursive:
            notes.append("recursive")
        print(f"  {f.frame:6d}  {f.name[:110]}" + (f"   [{'; '.join(notes)}]" if notes else ""))
    print(f"  not followed: {indirect} indirect calls in {sum(1 for f in reachable if f.indirect)} functions;"
          f" {len(recursive)} recursive; {sum(1 for f in reachable if f.moves_sp)} move the stack pointer")
    if chains:
        # The direct callees of the root, deepest first: where the stack goes besides the worst chain.
        print("  callees of the root, deepest first:")
        for callee in sorted(root.calls, key=lambda a: -depth[a])[:chains]:
            print(f"  {depth[callee]:6d}  {functions[callee].name[:110]}")
    print()
    return total


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("functions", nargs="+")
    ap.add_argument("--elf", default=DEFAULT_ELF, type=Path)
    ap.add_argument("--objdump", default=DEFAULT_OBJDUMP, type=Path)
    ap.add_argument("--chains", default=0, type=int, help="also list the root's N deepest callees")
    ap.add_argument("--fatal", action="store_true", help="also follow calls that end the firmware (abort, assert, throw)")
    args = ap.parse_args()
    for path in (args.elf, args.objdump):
        if not path.exists():
            sys.exit(f"not found: {path}")

    proc = subprocess.Popen([str(args.objdump), "-d", "-C", "--no-show-raw-insn", str(args.elf)],
                            stdout=subprocess.PIPE, text=True, errors="replace")
    functions = parse(proc.stdout, Image(args.elf))
    if proc.wait() != 0:
        sys.exit("objdump failed")
    resolve_calls(functions, args.fatal)

    missing = 0
    for wanted in args.functions:
        found = find(functions, wanted)
        if not found:
            print(f"{wanted}: no such function in {args.elf.name}\n")
            missing += 1
        for root in sorted(found, key=lambda f: f.address):
            report(functions, root, args.chains)
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
