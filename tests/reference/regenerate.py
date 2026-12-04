"""Regenerate offline known answers from pinned, local upstream source trees."""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import zlib

HERE = Path(__file__).resolve().parent
PINS = {
    "bips": "13283d7a644ba8e98efe41b937e921aa25328352",
    "mnemonic": "d4b106cdec196202d44628026fcb8fedc8ea50c1",
    "monero": "f1311d4237404ab7da76241dbf10e92a65132cc4",
    "polyseed": "91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8",
    "monero-polyseed": "4e838fba13ff4f0f279b072d9ab60c38af7a94b6",
    "monero-polyseed/external/rapidjson": "24b5e7a8b27f42fa16b96fc70aade9106cf7102f",
    "monero-polyseed/external/utf8proc": "b3e0f28adaec943ac25e3e27514dd6037e7a022e",
}
EPOCH = 1635768000
STEP = 2629746


def run(cmd, data=None):
    return subprocess.run(cmd, input=data, text=True, check=True,
                          stdout=subprocess.PIPE).stdout.strip()


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def prepare(refs, build):
    for name, expected in PINS.items():
        git = ["git", "-C", refs / name]
        require(run([*git, "rev-parse", "HEAD"]) == expected, f"{name} commit")
        require(not run([*git, "status", "--porcelain", "--untracked-files=normal"]),
                f"{name} must be a clean checkout")
    subprocess.run(["cmake", "-S", HERE, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                    f"-DREFS={refs}"], check=True)
    subprocess.run(["cmake", "--build", build, "--parallel", "3", "--target",
                    "legacy_reference", "poly_reference", "wallet_reference"], check=True)


def source_dictionary(path):
    return re.findall(r'^\s*"([a-zA-Z]+)",?\s*$', path.read_text(), flags=re.MULTILINE)


def faces(value, length):
    digits = []
    for _ in range(length):
        value, digit = divmod(value, 6)
        digits.append(str(digit + 1))
    require(value == 0, "input exceeds fixed roll count")
    return "".join(reversed(digits))


def row(name, fmt, year, month, birthday, rolls, value, phrase, dictionary):
    indices = [dictionary.index(word) for word in phrase.split()]
    return "\t".join((name, fmt, str(year), str(month), str(birthday), rolls,
                      value.to_bytes(32, "little").hex(), " ".join(map(str, indices)), phrase))


def bip39_vectors(refs):
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(refs / "mnemonic/src"))
    from mnemonic import Mnemonic

    upstream = Mnemonic("english")
    dictionary = (refs / "bips/bip-0039/english.txt").read_text().splitlines()
    require(upstream.wordlist == dictionary and len(dictionary) == 2048, "BIP-39 dictionary")
    for i, (entropy, phrase, stretched, _) in enumerate(
            json.loads((refs / "mnemonic/vectors.json").read_text())["english"]):
        if len(entropy) != 64:
            continue
        data = bytes.fromhex(entropy)
        require(upstream.to_mnemonic(data) == phrase and upstream.to_entropy(phrase) == data
                and upstream.to_seed(phrase, "TREZOR").hex() == stretched, f"Trezor vector {i}")
        value = int(entropy, 16)
        yield row(f"trezor-{i}", "bip39", 0, 0, 0, faces(value, 102), value, phrase, dictionary)


def legacy_vectors(refs, build):
    dictionary = source_dictionary(refs / "monero/src/mnemonics/english.h")
    require(len(dictionary) == 1626, "Legacy dictionary")
    order = 2**252 + 27742317777372353535851937790883648493
    values = [("one", 1), ("l-minus-1", order - 1)]
    with (refs / "monero/tests/crypto/tests.txt").open() as f:
        for i, line in enumerate(f):
            op, scalar, ok = line.split()
            if op == "check_scalar" and ok == "true":
                values.append((f"check-scalar-{i+1}", int.from_bytes(bytes.fromhex(scalar), "little")))
            if len(values) == 5:
                break
    for name, value in values:
        hex_le = value.to_bytes(32, "little").hex()
        oracle = build / "legacy_reference"
        phrase = run([oracle, "encode"], hex_le)
        words = phrase.split()
        require(len(words) == 25 and run([oracle, "decode"], phrase) == hex_le,
                f"{name} Core restoration")
        checksum = zlib.crc32("".join(w[:3] for w in words[:24]).encode("ascii")) % 24
        require(words[checksum] == words[24], f"{name} CRC32")
        if name == "check-scalar-1":
            # Force a wrong check word and a non-dictionary word.
            require(run([oracle, "decode"], " ".join(words[:24] + ["abbey"])) == "invalid",
                    "Core accepted incorrect check word")
            require(run([oracle, "decode"], "invalidword " + " ".join(words[1:])) == "invalid",
                    "Core accepted unknown word")
            # Reorder two complete uint32 groups. Their values stay representable.
            # Look for a different scalar whose original 25th word still validates.
            accepted = rejected = False
            for a in range(8):
                for b in range(a):
                    alt = words[:]
                    alt[3*a:3*a+3], alt[3*b:3*b+3] = alt[3*b:3*b+3], alt[3*a:3*a+3]
                    result = run([oracle, "decode"], " ".join(alt))
                    accepted |= result not in ("invalid", hex_le)
                    rejected |= result == "invalid"
                    if accepted and rejected:
                        break
                if accepted and rejected:
                    break
            require(accepted and rejected, "Core checksum collision and rejection not observed")
        yield row(f"legacy-{name}", "legacy", 0, 0, 0, faces(value - 1, 99), value, phrase, dictionary)


def polyseed_vectors(refs, build):
    directory = refs / "polyseed"
    dictionary = source_dictionary(directory / "src/lang_en.c")
    require(len(dictionary) == 2048, "Polyseed dictionary")
    src = (directory / "tests/tests.c").read_text(encoding="utf-8-sig")

    def test_value(i):
        body = re.search(r"rand_bytes" + str(i) + r"\[\] = \{([^}]+)\}", src)[1]
        data = bytearray(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{2})", body))
        data[-1] &= 63
        return int.from_bytes(data, "little")

    # This public counterexample uses secret shares 4 (word 2), 1 under the
    # four set birthday bits, and zero elsewhere. Monero auto-detection is ambiguous.
    default_collision = int.from_bytes(bytes.fromhex("01000000000000000000000010040100400000"),
                                       "little")
    cases = [("zero-default", 0, 2026, 12, False),
             ("zero-epoch", 0, 2021, 11, True),
             ("max-last", 2**150-1, 2107, 3, False),
             ("upstream-en1", test_value(1), 2022, 1, False),
             ("upstream-bytes2", test_value(2), 2021, 12, False),
             ("default-ambiguous", default_collision, 2026, 12, True)]
    phrases = {}
    for name, value, year, month, ambiguous in cases:
        month_start = datetime.datetime(year, month, 1, tzinfo=datetime.timezone.utc)
        stamp = max(int(month_start.timestamp()), EPOCH)
        birthday = (stamp - EPOCH) // STEP
        data = value.to_bytes(19, "little")
        command = [build / "poly_reference"]
        if ambiguous:
            command.append("--expect-ambiguous")
        result = run(command, f"{stamp} {data.hex()}\n")
        phrase, key_line = result.splitlines()
        phrases[name] = phrase
        decoded_time, key = key_line.split()
        salt = b"POLYSEED key" + bytes.fromhex("00ffffff") + bytes(4) + birthday.to_bytes(4, "little") + bytes(8)
        kdf = hashlib.pbkdf2_hmac("sha256", data.ljust(32, b"\0"), salt, 10000)
        require(int(decoded_time) == EPOCH + birthday * STEP and key == kdf.hex(), f"{name} KDF")
        if name == "upstream-en1":
            definition = re.search(r"g_phrase_en1\s*=([^;]+);", src)[1]
            require(phrase == "".join(re.findall(r'"([^"]+)"', definition)), "published Polyseed phrase")
        wallet = run([build / "wallet_reference"], phrase)
        require(wallet == ("ambiguous" if ambiguous else key_line), f"{name} wallet restore")
        yield row(f"poly-{name}", "polyseed", year, month, birthday, faces(value, 60), value,
                  phrase, dictionary)

    retry = phrases["default-ambiguous"] + "\n" + phrases["zero-default"] + "\n"
    require(run([build / "wallet_reference", "--check-retry"], retry) == "", "wallet create retry")
    for value in (0, 1, 2**150 - 1):
        output = run([build / "poly_reference", "--scan"], "0 " + value.to_bytes(19, "little").hex())
        require(output == ("0" if value == 0 else ""), "unexpected auto-detection result in birthday sweep")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("refs", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, help="write TSV (default compares to the tracked file)")
    args = parser.parse_args()
    refs, build = args.refs.resolve(), args.build.resolve()
    prepare(refs, build)
    records = ["# PUBLIC TEST DATA ONLY. See tests/reference/README.md.",
               "# id\tformat\tyear\tmonth\tbirthday\tfaces\tsampled LE32 hex\tindices\twords",
               *bip39_vectors(refs), *legacy_vectors(refs, build), *polyseed_vectors(refs, build)]
    data = ("\n".join(records) + "\n").encode("ascii")
    if args.output:
        args.output.write_bytes(data)
    else:
        require(data == (HERE / "vectors.tsv").read_bytes(), "upstream vector TSV bytes differ")
    print(f"{len(records)-2} public vectors checked against upstream")


if __name__ == "__main__":
    main()
