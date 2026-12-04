"""Exercise the RP2350 SRAM image format using only local files and a public test key.

Follow p1h/README.md for the pinned SDK (including its Mbed TLS submodule) and
USB-disabled picotool with signing support. Add -DPICO_NO_FLASH=1 to a fresh
firmware/README.md Release build. All signed images are temporary test files.
Run: python3 tools/check-sram-image.py SDK_GIT_CHECKOUT PICOTOOL_BIN RAM_BUILD/bob39.elf
"""

import argparse
from pathlib import Path
import re
from struct import unpack_from
import subprocess
from tempfile import TemporaryDirectory


SDK = "079c6f39023649b154152db30f1d781e884879bc"
FIXTURE = "bf777d897e2a3fdd2b34f9505cd1defd8a5ebd01"
PUBLIC_KEY = ("61826D3101465B8001F78B54DEEFD08ABE6C45C62305832A09AFBC831B1877D3"
              "B0312DDDA962AC9D5073772CBB6C559D2735C331BF68DB4C5145DE7B43DC5263")


def require(condition, message):
    if not condition:
        raise SystemExit(message)


def fields(report, label):
    return re.findall(r"^ " + re.escape(label) + r":[ \t]+([^\n]+)$", report, re.MULTILINE)


def check_signature(report, status):
    # Use the signed metadata block, not just the summary's first status.
    signed = [block for block in report.split("Metadata Block ")[1:] if fields(block, "public key")]
    require(len(signed) == 1, "expected one signed metadata block")
    block = signed[0]
    require(fields(block, "public key") == [PUBLIC_KEY], "unexpected signing key")
    require(fields(block, "hash") == [status] and fields(block, "signature") == [status],
            "unexpected digest/signature result")
    return block


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("sdk_checkout", "picotool", "ram_elf"):
        parser.add_argument(argument, type=Path)
    args = parser.parse_args()
    tool = args.picotool.resolve(strict=True)
    elf = args.ram_elf.resolve(strict=True)
    git = ["git", "-C", args.sdk_checkout, "--no-replace-objects"]
    fixture = subprocess.check_output([*git, "rev-parse", SDK + ":tools/example_keys/private.pem"],
                                      text=True).strip()
    require(fixture == FIXTURE, "unexpected SDK test fixture")
    require(subprocess.check_output([tool, "version", "-s"], text=True).strip() == "2.3.1",
            "use pinned picotool 2.3.1")
    original = subprocess.check_output([tool, "info", "-a", elf], text=True)
    require(fields(original, "name") == ["bob39"] and
            fields(original, "binary start") == ["0x20000000"] and
            fields(original, "pico_board") == ["pico2"] and
            fields(original, "sdk version") == ["2.3.1"] and
            fields(original, "build attributes") == ["Release"], "expected SRAM-linked BOB39 Release")

    with TemporaryDirectory(prefix="bob39-sram-test-") as directory:
        work = Path(directory)
        key = work / "published-sdk-example.pem"
        with key.open("xb") as output:
            subprocess.run([*git, "cat-file", "blob", FIXTURE], stdout=output, check=True)
        signed, package = work / "example.elf", work / "example.uf2"
        subprocess.run([tool, "seal", "--quiet", "--hash", "--sign", elf, signed, key], check=True)
        subprocess.run([tool, "uf2", "convert", "--quiet", signed, package, "-o", "0x10000000",
                        "--family", "rp2350-arm-s", "--abs-block"], check=True)
        block = check_signature(subprocess.check_output([tool, "info", "-a", package], text=True),
                                "verified")
        copies = re.findall(r"^ load map entry \d+:\s+(.+)$", block, re.MULTILINE)
        require(len(copies) == 1, "expected one signed LOAD_MAP entry")
        address_pattern = r"(0x[0-9a-fA-F]+)"
        copy = re.fullmatch(f"Copy {address_pattern}->{address_pattern} to "
                            f"{address_pattern}->{address_pattern}", copies[0])
        require(copy, "expected a single flash-to-SRAM LOAD_MAP")
        src, end, dst, limit = (int(value, 16) for value in copy.groups())
        require(src == 0x10000000 and dst == 0x20000000 and
                0 < end - src == limit - dst <= 0x82000, "unexpected LOAD_MAP extents")
        entry = fields(block, "entry point")
        require(len(entry) == 1, "expected one signed entry point")
        point = re.fullmatch(f"EP {address_pattern}, SP {address_pattern}", entry[0])
        require(point and fields(block, "vector table") == [hex(dst)], "unexpected entry metadata")
        ep, sp = (int(value, 16) for value in point.groups())
        require(dst <= ep < limit and ep & 1 and limit <= sp <= 0x20082000 and sp % 8 == 0,
                "unexpected entry point or initial stack")

        data = bytearray(package.read_bytes())
        middle = src + (end - src) // 2
        vectors = None
        modified = False
        for offset in range(0, len(data), 512):
            address, size = unpack_from("<II", data, offset + 12)
            if address == src:
                vectors = unpack_from("<II", data, offset + 32)
            if address <= middle < address + size:
                data[offset + 32 + middle - address] ^= 1
                modified = True
        require(vectors == (sp, ep) and modified, "UF2 payload does not match signed metadata")
        damaged = work / "negative-control.uf2"
        damaged.write_bytes(data)
        check_signature(subprocess.check_output([tool, "info", "-a", damaged], text=True), "incorrect")
        print(f"{copies[0]} | vector {dst:#x}, entry {ep:#x}, SP {sp:#x}")
        print("Public SDK fixture hash/signature verified; altered payload hash/signature incorrect.")


if __name__ == "__main__":
    main()
