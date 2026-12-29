"""What check_architecture.py asks of the code of every layer, not only of an app: no way around the include rules, no
task of its own, no clock in logic, nothing drawn in wiring/, and tests that check something.

Limits: these are patterns, not a compiler. A function that is declared by hand is seen where the compiler can take it for
nothing else: at file level, or anywhere with `extern`. Not seen: one that is declared in a header, or behind a macro
without a semicolon.
"""
import re
from pathlib import Path

from architecture_app_contract import reads_a_clock
from architecture_layers import NEEDS_THE_WATCH, layer_of
from architecture_statics import file_level
from cpp_text import A_TEST, with_empty_strings, without_disabled_lines, without_templates

OWN_TASK = re.compile(r"\bstd::(?:thread|async|jthread)\b(?!\s*::)|\b(?:xTaskCreate\w*|pthread_create)\s*\(")
TASKS_ARE_MADE_IN = "services/background_task/"

DIRECTIVE = re.compile(r"^[ \t]*#(?:.*\\\n)*.*$", re.M)
ATTRIBUTE = re.compile(r"\[\[.*?\]\]|__attribute__\s*\(\(.*?\)\)", re.S)
EXTERN_C_BLOCK = re.compile(r'\bextern\s*""\s*\{')
NO_PROTOTYPE = re.compile(r"\b(?:using|typedef|return|static|template|friend|operator|constexpr|constinit)\b")
# [1] what is before the name, [2] the name, [3] the parameters, which may hold a pointer to a function
FUNCTION = re.compile(r'\s*((?:extern\b\s*(?:"")?)?[\w:\s*&]*[\s*&:])(\w+)\s*\(((?:[^()]|\([^()]*\))*)\)\s*(?:noexcept\s*)?(?:->.*)?', re.S)
EXTERN_FUNCTION = re.compile(r'\bextern\b\s*(?:"")?[\w:\s*&]*[\s*&](\w+)\s*\((?!\s*\*)[^;{}]*\)\s*(?:noexcept\s*)?;')
BUILT_IN_TYPE = r"(?:void|bool|char|short|int|long|float|double|unsigned|size_t|u?int\d+_t)"
# `int`, `lv_obj_t *`, `Thing thing`, `const Thing &thing`, `void (*done)(int)`. With a space on both sides, `a * b` is a
# multiplication, and `int(a)` and `new Thing` are values.
PARAMETER = re.compile(rf"\s*(?!(?:new|sizeof|not)\b)(?:(?:{BUILT_IN_TYPE}\b\s*)+|"
                       r"(?:\w+\s+)*[\w:]+(?:\s+[*&]+|[*&]+\s*|\s+)(?:const\s+)?\w*\s*|"
                       r".*\(\s*\*\s*\w*\s*\)\s*\(.*)", re.S)
A_CALCULATION = re.compile(r"\s[*&]+\s")

# lv_label_create(), lv_obj_set_style_bg_color(), lv_style_set_bg_color(), ui_create_card(). A timer or a group is no widget.
DRAWS = re.compile(r"\b(lv_(?!timer_|group_|display_|indev_)\w+_create|lv_obj_(?:set|add)_style\w*|lv_style_(?:init|set)\w*|ui_create_\w+)\s*\(")

# The functions of the BHI260AP's driver (SensorLib 0.5.1) that fetch an answer from its status channel: all that lead to
# bhy2_hif_get_status_fifo() or bhy2_hif_wait_status_ready(), without the reading of the queue. The others read a register,
# send something or stay on the watch. A name is enough: it may go through a pointer or a macro.
# SensorLib's getConfigure(), getPhySensorInfo() and getSensorInfo() ask too and are not refused. They have room for 12, 20 and
# 28 bytes, which is what the data sheet says (tables 75, 69 and 74). Nobody measured their answers, and nobody here uses them.
ASKS_THE_SENSOR = re.compile(
    r"\b(?:bhi3_(?:\w+_)?get_\w+|"
    r"bhy2_(?:klio|swim|head_tracker)_(?:get|read|similarity)_\w+|"
    r"bhy2_(?:hif_)?(?:get_(?:parameter|sensor_info|phys_sensor_info|sensor_ctrl|bsx_state|status_fifo(?:_async)?|post_mortem(?:_data)?|"
    r"fifo_ctrl|fifo_wmark_\w+|virt_sensor_cfg|virt_sensor_list|orientation_matrix|sic_matrix|calibration_profile)|"
    r"set_fifo_wmark_\w+|perform_self_test|perform_foc|do_self_test|do_foc|soft_passthrough_transfer|exec_soft_passthrough|"
    r"erase_flash|upload_firmware_to_flash(?:_partly)?|upload_to_flash(?:_partly)?|wait_status_ready|read_status|"
    r"update_virtual_sensor_list))\b")

INCLUDE_LINE = re.compile(r"^[ \t]*#[ \t]*include\b.*$", re.M)
SAYS_THAT_IT_CHECKS = re.compile(r"expect|assert|check|verif|fail|closes_properly", re.I)


def is_test(name):
    return bool({"tests", "tools"}.intersection(Path(name).parts))


def declares_a_function(before, parameters):
    """Whether `before name(parameters);` can only be a function, and not an object made with arguments."""
    if re.search(r"\b(?:extern|void)\b", before) or not parameters.strip():
        return True
    return any(PARAMETER.fullmatch(one) and not A_CALCULATION.search(one)
               for one in (parameter.split("=")[0] for parameter in parameters.split(",")))


def functions_of_other_files(text):
    """The functions a .cpp declares and does not define."""
    code = DIRECTIVE.sub("", ATTRIBUTE.sub("", without_templates(with_empty_strings(text))))
    declared, defined = set(EXTERN_FUNCTION.findall(code)), set()
    for statement in file_level(EXTERN_C_BLOCK.sub("namespace {", code)):
        head, brace, _ = statement.partition("{")
        if brace:           # a macro without a semicolon may stand before it
            defined.update(function[2] for function in FUNCTION.finditer(head))
        function = None if brace else FUNCTION.fullmatch(head)
        if function and function[1].strip() and not NO_PROTOTYPE.search(head) and declares_a_function(function[1], function[3]):
            declared.add(function[2])
    return sorted(name for name in declared - defined if not name.startswith("__"))     # __real_x() is the linker's


def check_declared_functions(name, text):
    if name.endswith(".cpp") and not is_test(name):
        for function in functions_of_other_files(text):
            yield (f"declared-by-hand {name} {function}(): include the header that declares it; what this folder may not "
                   "include is handed to it by whoever makes it")


def check_tasks(name, code):
    if not is_test(name) and not name.startswith(TASKS_ARE_MADE_IN) and OWN_TASK.search(code):
        yield f"own-task {name}: use BackgroundTask of {TASKS_ARE_MADE_IN}"


def check_sensor_driver(name, code):
    """bhy2_get_fifo_ctrl() has room for 16 bytes, its answer has 20: it stayed in the chip and held the signal line high for good."""
    if not is_test(name):
        for function in sorted(set(ASKS_THE_SENSOR.findall(code))):
            yield (f"asks-the-sensor {name} {function}: an answer that the driver leaves in the chip silences the sensor. "
                   "Do without it, or measure on the watch how long the answer is (the data sheet says 16 bytes where the chip "
                   "sends 20) and allow it in tools/architecture_code_rules.py")


def check_clock(name, code):
    """An app's own logic is asked by architecture_app_contract.py."""
    layer = layer_of(name).kind
    is_logic = layer == "services" and not NEEDS_THE_WATCH.intersection(Path(name).parts)
    if (is_logic or layer == "core" and not name.startswith("core/time/")) and reads_a_clock(code):
        yield f"reads-a-clock {name}: let it be handed a Clock of core/time/clock.h"


def check_wiring(name, code):
    """wiring/ has no tests, so nothing may be in it that needs one. Logic is not seen here: a person looks for that."""
    if layer_of(name).kind == "wiring":
        for function in sorted(set(DRAWS.findall(code))):
            yield f"draws-in-wiring {name} {function}(): wiring/ only connects; a widget is made in shell/ or ui_kit/, with a test"


def check_test_file(name, code):
    if not A_TEST.search(code):
        return
    code = without_disabled_lines(code)
    beside_the_names = A_TEST.sub("", INCLUDE_LINE.sub("", code))
    if A_TEST.search(code) and not SAYS_THAT_IT_CHECKS.search(beside_the_names):
        yield (f"checks-nothing {name}: a TEST() needs an EXPECT_…() of tools/host_test.h; a function that checks for it "
               "says so in its name, as expect_text() does")
