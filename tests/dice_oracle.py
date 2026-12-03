"""TC-MATH-01..07. Public integers from CRYPTO_SPEC, encoded as base-six faces.

Usage: python3 tests/dice_oracle.py path/to/dice_test
Only the host test consumes these records. No production diagnostic is linked.
"""
import subprocess
import sys


def die_faces(value, length):
    digits = []
    for _ in range(length):
        value, digit = divmod(value, 6)
        digits.append(str(digit + 1))
    assert not value
    return "".join(reversed(digits))


def public_cases(n, modulus, q):
    # Every quotient transition, including the first rejected integer.
    values = {6**n - 1}
    for multiple in range(q + 1):
        values.update(multiple * modulus + delta for delta in (-1, 0, 1))

    # Carries across individual bits and bytes, including bigint capacity edges.
    for k in range((6**n).bit_length()):
        values.update((1 << k) + delta for delta in (-1, 0, 1))

    # Check each prefix of all-six, alternating and ascending-face public inputs.
    for pattern in ("6", "16", "61", "123456"):
        value = 0
        for index in range(n):
            value = value * 6 + int(pattern[index % len(pattern)]) - 1
            values.add(value)
    return sorted(x for x in values if 0 <= x < 6**n)


def vectors():
    order = 2**252 + 27742317777372353535851937790883648493
    formats = ((102, 2**256, 203), (99, order - 1, 15), (60, 2**150, 34))
    for fmt, (n, modulus, expected_q) in enumerate(formats):
        total = 6**n
        q, rejected = divmod(total, modulus)
        assert q == expected_q
        threshold = q * modulus
        assert threshold + rejected == total and 0 <= rejected < modulus
        assert (total - 1).bit_length() == (264, 256, 156)[fmt]
        # For each y < M, accepted preimages are y + j*M for every 0 <= j < q.
        for x in public_cases(n, modulus, q):
            faces = die_faces(x, n)
            expected = "R"
            if x < threshold:
                y = (x % modulus) + (fmt == 1)
                expected = y.to_bytes(32, "little").hex()
            yield f"{fmt} {faces} {expected}\n"


if __name__ == "__main__":
    subprocess.run([sys.argv[1]], input="".join(vectors()), text=True, check=True)
