"""Count exactly the Monero English Polyseeds rejected by pinned language detection.

Run after regenerate.py, giving the path to its poly_reference executable.
The model fixes coin, all feature bits and encryption to zero. At each of 1024
birthdays the domain is the 2**150 secrets. No sampling is used.
"""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
from itertools import product
from math import log, log1p, prod
from pathlib import Path
import subprocess

FIELD_SIZE = 2048
BIRTHDAYS = 1024
SECRETS = 1 << 150


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read_maps(oracle):
    output = subprocess.check_output([oracle, "--word-maps"], text=True)
    maps = {}
    for line in output.splitlines():
        name, *fields = line.rsplit(" ", FIELD_SIZE)
        mapping = list(map(int, fields))
        require(name not in maps and len(mapping) == FIELD_SIZE and
                all(-1 <= i < FIELD_SIZE for i in mapping), f"invalid {name} map")
        maps[name] = mapping
    require(len(maps) == 9 and "French" in maps, "expected all nine alternative dictionaries")
    return maps


def ambiguity_terms(maps):
    # For a word set S, let I(S) mean all 16 English word indices lie in S.
    # The alternative language's condition is I(matched) - I(same_index).
    # Take the union incrementally via U + D - U*D. Products of indicators
    # are intersections of their word sets, including across languages.
    union = Counter()
    for mapping in maps.values():
        matched = frozenset(i for i, j in enumerate(mapping) if j >= 0)
        same_index = frozenset(i for i, j in enumerate(mapping) if j == i)
        changes = Counter({matched: 1})
        changes[same_index] -= 1
        for words, multiplier in union.items():
            changes[words & matched] -= multiplier
            changes[words & same_index] += multiplier
        union.update(changes)
        union = Counter({s: k for s, k in union.items() if s and k})
    return union


def double(x):
    # The pinned GF(2^11) reduction polynomial is x^11 + x^2 + 1.
    return (x << 1) ^ (0x805 if x & 0x400 else 0)


def walsh_transform(row):
    half = 1
    while half < FIELD_SIZE:
        for start in range(0, FIELD_SIZE, 2 * half):
            for i in range(start, start + half):
                left, right = row[i], row[i + half]
                row[i], row[i + half] = left + right, left - right
        half *= 2


def counts_by_birthday(words):
    # For each degree j, group the possible contributions 2^j * c[j] by
    # metadata (the low bit). c[0] is the checksum and has no metadata.
    spectra = []
    indices = sorted(words)
    contributions = indices
    for degree in range(16):
        rows = [[0] * FIELD_SIZE for _ in range(2)]
        for index, term in zip(indices, contributions):
            parity = index & 1 if degree else 0
            rows[parity][term] += 1
        for row in rows:
            walsh_transform(row)
        spectra.append(rows)
        contributions = [double(term) for term in contributions]

    # XOR convolution counts combinations with a given checksum. In transform
    # space it is multiplication. For syndrome zero, the inverse transform
    # needs only the average. Keep all intermediates as arbitrary-size integers.
    sums = [0] * BIRTHDAYS
    for frequency in range(FIELD_SIZE):
        fixed = prod(rows[0][frequency] for rows in spectra[:6])  # c[0], five zero features
        if fixed == 0:
            continue
        prefixes = [fixed]
        for even, odd in spectra[6:]:
            choices = (even[frequency], odd[frequency])
            if choices == (0, 0):
                break
            prefixes = [prefix * factor for prefix in prefixes for factor in choices]
        else:
            for birthday, contribution in enumerate(prefixes):
                sums[birthday] += contribution
    require(all(n >= 0 and n % FIELD_SIZE == 0 for n in sums), "invalid Walsh counts")
    return [n // FIELD_SIZE for n in sums]


def horner_count(words, birthday):
    # Independent direct recurrence for a specific birthday. States hold
    # partial polynomial evaluations, with no transform or inverse.
    counts = {0: 1}
    for degree in range(15, 0, -1):
        parity = (birthday >> (15 - degree)) & 1
        choices = [word for word in words if word & 1 == parity]
        following = Counter()
        for state, multiplicity in counts.items():
            for word in choices:
                following[double(state ^ word)] += multiplicity
        counts = following
    return sum(counts.get(word, 0) for word in words)


def multiply_by_power(x, degree):
    for _ in range(degree):
        x = double(x)
    return x


def dual_checksum_groups(columns):
    # Index each half by both 11-bit checksum contributions packed together.
    groups = defaultdict(list)
    for choices in product(*columns):
        syndrome = 0
        for _, pair_contribution in choices:
            syndrome ^= pair_contribution
        groups[syndrome].append(tuple(i for i, _ in choices))
    return groups


def check_two_valid(oracle, french):
    # At birthday 60, fix the first nine data words to the first eligible
    # word and limit the final six to the first 12, in English index order.
    # Each language has the same metadata bit in each column.
    birthday = 60
    matched = [(i, j) for i, j in enumerate(french) if j >= 0]
    columns = []
    for degree in range(1, 16):
        parity = (birthday >> (15 - degree)) & 1
        eligible = [(i, j) for i, j in matched if (i & 1) == (j & 1) == parity]
        limit = 1 if degree <= 9 else 12
        columns.append([(i, multiply_by_power(i, degree) << 11 | multiply_by_power(j, degree))
                        for i, j in eligible[:limit]])
    left = dual_checksum_groups(columns[:12])
    right = dual_checksum_groups(columns[12:])
    total = 0
    witness = None
    for en_check, fr_check in matched:
        for syndrome, left_words in left.items():
            right_words = right.get(syndrome ^ (en_check << 11 | fr_check))
            if right_words:
                total += len(left_words) * len(right_words)
                if witness is None:
                    witness = left_words[0] + right_words[0]
    require(total == 203 and witness is not None, "dual-checksum subset count")

    # Supply the first witness's public input to the actual library. Its
    # secret stream is 18 full bytes (MSB first), then the low six bits of
    # byte 19. --check-dual verifies both explicit decodes and MULT_LANG.
    stream = 0
    for word in witness:
        stream = (stream << 10) | (word >> 1)
    data = (stream >> 6).to_bytes(18, "big") + bytes([stream & 63])
    timestamp = 1635768000 + birthday * 2629746
    output = subprocess.check_output([oracle, "--check-dual"], text=True,
                                     input=f"{timestamp} {data.hex()}\n")
    require(not output, "unexpected dual-checksum output")
    print(f"birthday {birthday}: {total} dual-checksum phrases in restricted subset, one verified upstream")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("poly_reference", type=Path)
    args = parser.parse_args()
    oracle = args.poly_reference.resolve()
    maps = read_maps(oracle)
    counts = [0] * BIRTHDAYS
    for words, multiplier in ambiguity_terms(maps).items():
        by_date = counts_by_birthday(words)
        for birthday in (0, 60):
            require(by_date[birthday] == horner_count(words, birthday), "Horner cross-check")
        for birthday, count in enumerate(by_date):
            counts[birthday] += multiplier * count
    for birthday, expected in {0: 90437561420739672193908963408414,
                               60: 47352166283187366191733697598555,
                               1023: 17940596026819946268880426887783}.items():
        require(counts[birthday] == expected, f"birthday {birthday} count")
    require(all(0 <= n <= SECRETS for n in counts), "excluded count outside domain")
    digest = sha256("".join(f"{n}\n" for n in counts).encode("ascii")).hexdigest()
    require(digest == "92b3636e6b6435828f710232bdffac276a5f54ffdac0863d915575486ef0612d",
            "all-birthdays digest")
    print(f"SHA256 of 1024 decimal excluded counts, LF terminated: {digest}")
    baseline_rolls = 60 / ((6**60 // SECRETS) * SECRETS / 6**60)
    for birthday in sorted({0, 60, 1023, counts.index(min(counts)), counts.index(max(counts))}):
        excluded = counts[birthday]
        fraction = excluded / SECRETS
        loss = -log1p(-fraction) / log(2)
        extra_rolls = baseline_rolls * fraction / (1 - fraction)
        print(f"birthday {birthday}: excluded {excluded}, accepted {SECRETS - excluded}, "
              f"fraction {fraction:.9g}, entropy loss {loss:.9g} bits, "
              f"expected rolls {baseline_rolls / (1 - fraction):.15g}, extra rolls {extra_rolls:.9g}")
    check_two_valid(oracle, maps["French"])


if __name__ == "__main__":
    main()
