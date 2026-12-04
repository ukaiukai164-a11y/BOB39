"""Independent mainnet wallet account oracle for the six tracked public Polyseeds."""
from dataclasses import dataclass, field
from hashlib import pbkdf2_hmac, sha256
from pathlib import Path

from Cryptodome.Hash import keccak
from nacl.bindings import crypto_scalarmult_ed25519_base_noclamp

VECTORS = Path(__file__).with_name("vectors.tsv")
PUBLIC_TSV_SHA256 = "bb2ca213208588a36682efa6f84a744beefba914edea1ac322c58680e014f50d"
ORDER = 2**252 + 27742317777372353535851937790883648493
ALPHABET = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz"


@dataclass(frozen=True)
class Case:
    name: str
    birthday: int
    phrase: str = field(repr=False)
    spend: str = field(repr=False)
    view: str = field(repr=False)
    address: str = field(repr=False)


def keccak256(data):
    return keccak.new(digest_bits=256, data=data).digest()


def scalar(data):
    return (int.from_bytes(data, "little") % ORDER).to_bytes(32, "little")


def address58(payload):
    # Monero converts each block to a fixed-width Base58 numeral separately.
    widths = (0, 2, 3, 5, 6, 7, 9, 10, 11)
    encoded = []
    for start in range(0, len(payload), 8):
        block = payload[start:start + 8]
        number = int.from_bytes(block, "big")
        digits = []
        for _ in range(widths[len(block)]):
            number, remainder = divmod(number, 58)
            digits.append(ALPHABET[remainder])
        encoded.extend(reversed(digits))
    return "".join(encoded)


def public_polyseed_cases():
    data = VECTORS.read_bytes()
    if sha256(data).hexdigest() != PUBLIC_TSV_SHA256:
        raise ValueError("expected the pinned public vector file")
    cases = []
    for line in data.decode("ascii").splitlines():
        if line.startswith("#"):
            continue
        name, fmt, _, _, birthday, _, value, _, phrase = line.split("\t")
        if fmt != "polyseed":
            continue
        birthday = int(birthday)
        # Monero coin 0, the unmodified birthday, features 0 and four padding bytes.
        salt = (b"POLYSEED key\x00\xff\xff\xff" + bytes(4)
                + birthday.to_bytes(4, "little") + bytes(8))
        key = pbkdf2_hmac("sha256", bytes.fromhex(value), salt, 10000)
        spend = scalar(key)
        view = scalar(keccak256(spend))
        public_spend = crypto_scalarmult_ed25519_base_noclamp(spend)
        public_view = crypto_scalarmult_ed25519_base_noclamp(view)
        # Mainnet primary standard address: network prefix 18 and 4-byte Keccak checksum.
        payload = bytes([18]) + public_spend + public_view
        address = address58(payload + keccak256(payload)[:4])
        cases.append(Case(name, birthday, phrase, spend.hex(), view.hex(), address))
    if len(cases) != 6:
        raise ValueError("expected six public Polyseed fixtures")
    return cases
