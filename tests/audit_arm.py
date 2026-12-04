"""Check reviewed code-generation properties of the pinned GNU ARM Release ELF.

Usage: python3 tests/audit_arm.py TOOLCHAIN/bin build/bob39.elf
Changes to code generation require disassembly review before updating checks.
These checks inspect functions retained by the link, not runtime device state.
"""

import argparse
from pathlib import Path
import re
import subprocess


def require(condition, reason):
    if not condition:
        raise SystemExit(reason)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool_bin", type=Path)
    parser.add_argument("elf", type=Path)
    args = parser.parse_args()

    def run(tool, *options):
        exe = args.tool_bin / ("arm-none-eabi-" + tool)
        return subprocess.check_output([exe, *options, args.elf], text=True)

    symbols = {}
    for line in run("nm", "--defined-only", "-C").splitlines():
        address, kind, name = line.split(maxsplit=2)
        symbols[name] = (int(address, 16), kind)

    for name in ("main", "_reset_handler", "isr_hardfault", "board::locked()",
                 "runtime_init_usb_power_down", "hold_non_core0_in_bootrom",
                 "i2c_write_blocking_internal", "bob39::app::Controller::generate()",
                 "bob39::app::Controller::clear_data()"):
        require(name in symbols, "missing expected production symbol: " + name)
    require(symbols["__StackTop"][0] - symbols["__StackBottom"][0] == 2048,
            "review main-stack reservation")

    # Match implementations, not discarded objects from the map or data symbols
    # such as print_mutex. The SDK powers down USB and initializes IRQ vectors.
    excluded = re.compile(
        r"(?:stdio_|uart_|tusb_|tud_|dcd_|dma_|semihost|cyw43_|"
        r"multicore_launch_core1|flash_range_(?:erase|program)|flash_do_cmd|"
        r"otp_program|rom_func_otp_access|p1h::(?:SessionController|DemoProgress)::|"
        r"(?:__wrap_)?(?:printf|vprintf|fprintf|puts|putchar|_write|malloc|free)$)"
    )
    unexpected = [name for name, (_, kind) in symbols.items()
                  if kind in "TtWw" and excluded.match(name)]
    require(not unexpected, "review unexpected linked functions: " + ", ".join(unexpected))

    dis = run("objdump", "-dC")
    functions = {}
    for block in dis.split("\n\n"):
        heading, _, body = block.partition("\n")
        match = re.fullmatch(r"[0-9a-f]+ <(.+)>:", heading)
        if match:
            functions[match[1]] = body

    def body(prefix, clone=False):
        matches = [code for name, code in functions.items()
                   if name.startswith(prefix) and ("[clone .strub." in name) == clone
                   and "[clone .constprop." not in name]
        require(len(matches) == 1, "review function selection: " + prefix)
        return matches[0]

    # In this build GCC inlines strub_leave. Check the zero store in the
    # descending loop after the call, in addition to the clone entry marking SP.
    for prefix in ("bob39::encode(", "p1h::SessionUi::draw(",
                   "p1h::Frame::Line::text(", "p1h::Frame::Line::number("):
        wrapper = body(prefix)
        clone = body(prefix, clone=True)
        require(re.search(r"\bstrhi\.w\s+sp,", clone), "missing SP watermark in " + prefix)
        zero_loop = re.search(
            r"\bbl\s+[^\n]*\[clone \.strub\.[^\n]*\n.*?"
            r"\bmovs\s+(r\d+), #0\n[^\n]*\bstr\.w\s+\1, \[r\d+, #-4\]!\n"
            r"[^\n]*\bcmp\s+[^\n]*\n[^\n]*\bbcc\.n\b", wrapper, re.DOTALL)
        require(zero_loop, "missing post-call strub zero loop in " + prefix)

    # The deepest glyph frame saves the caller's dictionary pointer. Without
    # its watermark the caller's loop would not reach that frame.
    glyph = body("p1h::Frame::glyph_at(", clone=True)
    text = body("p1h::Frame::Line::text(", clone=True)
    require(re.search(r"\bstrhi\.w\s+sp,", glyph), "missing glyph SP watermark")
    call = re.search(r"\bbl\s+[^\n]*Frame::glyph_at[^\n]*\[clone \.strub\.", text)
    require(call and re.search(r"\bstr\.w\s+\w+, \[\w+, #-4\]!", text[call.end():]),
            "review glyph call and stack scrub")
    require("p1h::Frame::clear()" in body("p1h::refresh_display("),
            "review source framebuffer lifetime")
    require(re.search(r"\bstrb\s+", body("bob39::secure_erase(")), "missing volatile byte store")
    print("Pinned ARM Release link and stack-scrub checks passed.")


if __name__ == "__main__":
    main()
