# Builds tests together with LVGL and runs them. Sourced by run_lvgl_host_test.sh and run_app_tests.sh, which set
# ROOT (examples/factory) and BUILD (test_folder.sh).

# LVGL's defaults, with what matters here as in src/lv_conf.h; memory from ui_kit/tests/lvgl/lvgl_memory.cpp, which
# counts what it refuses, so LVGL's own check for that is off.
SETTINGS=( -DLV_CONF_SKIP -DLV_DEF_REFR_PERIOD=16 -DLV_USE_STDLIB_MALLOC=LV_STDLIB_CUSTOM -DLV_USE_QRCODE=1
           -DLV_FONT_MONTSERRAT_12=1 -DLV_FONT_MONTSERRAT_16=1 -DLV_FONT_MONTSERRAT_18=1 -DLV_FONT_MONTSERRAT_20=1
           -DLV_FONT_MONTSERRAT_22=1 -DLV_FONT_MONTSERRAT_24=1 -DLV_FONT_MONTSERRAT_28=1 -DLV_FONT_MONTSERRAT_32=1 -DLV_FONT_MONTSERRAT_48=1
           -DLV_USE_ASSERT_NULL=1 -DLV_USE_ASSERT_MALLOC=0 "-DLV_ASSERT_HANDLER=__builtin_trap();" )
LVGL_FLAGS=( -O1 -g -w -fno-omit-frame-pointer -fsanitize=address "${SETTINGS[@]}" )

SOURCES=()
LIBRARY=()          # sources of which only those that something asks for get into the program, as of core/ and the services

add_app() {         # <apps/id>: everything of the app that needs no hardware, to SOURCES
    local part source
    for part in domain application ui tests/lvgl; do
        for source in "$1/$part"/*.cpp; do
            if [ -f "$source" ]; then SOURCES+=( "$source" ); fi
        done
    done
}

build_lvgl() {      # <LVGL folder>
    local sources=() source
    while IFS= read -r source; do sources+=( "$source" ); done < <(find "$1/src" -name '*.c' | sort)
    "$ROOT/tools/build_host_program.py" --out "$BUILD/lvgl.a" -- "${LVGL_FLAGS[@]}" -- "${sources[@]}"
}

run_on_lvgl() {     # <LVGL folder>, with SOURCES and LIBRARY
    local lvgl version flags link source library=( ${LIBRARY[@]+"${LIBRARY[@]}"} )
    for source in "$ROOT"/core/{lifecycle,log,memory,time}/*.cpp "$ROOT"/services/*/*.cpp "${SIMULATED[@]/#/$ROOT/}"; do
        if [ -f "$source" ]; then library+=( "$source" ); fi
    done
    lvgl="$(cd "$1" && pwd)"
    version="$(sed -n 's/.*"version": *"\([0-9.]*\)".*/\1/p' "$lvgl/library.json" | head -1)"
    build_lvgl "$lvgl"
    flags=( -std=c++17 -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -fno-omit-frame-pointer
            -fsanitize=address,undefined -fno-sanitize-recover=undefined
            -DLIFECYCLE_HOST_TEST -DLVGL_HOST_TEST "${SETTINGS[@]}" -I"$ROOT" -isystem "$lvgl" )
    link=( "$BUILD/lvgl.a" )
    if [ ${#library[@]} -gt 0 ]; then
        "$ROOT/tools/build_host_program.py" --out "$BUILD/library.a" -- "${flags[@]}" -- "${library[@]}"
        link=( "$BUILD/library.a" "${link[@]}" )
    fi
    "$ROOT/tools/build_host_program.py" --out "$BUILD/lvgl_test" -- "${flags[@]}" -- \
        "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/core/app/*.cpp "${SOURCES[@]}" -- "${link[@]}"
    echo "LVGL $version:"
    run_tests "$BUILD/lvgl_test"
}
