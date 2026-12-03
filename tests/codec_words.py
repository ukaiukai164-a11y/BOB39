"""CV-07: compare the complete ordered firmware dictionaries with upstream digests."""
import hashlib
import re
from pathlib import Path

TABLES = Path(__file__).resolve().parents[1] / "core" / "third_party"
EXPECTED = [
    ("bip39_english.inc", 2048, "2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda"),
    ("legacy_english.inc", 1626, "eaa6bce7dd92f4d6dd74f224264e0ef4ad21095d68ec77616b26ceb599baf4f7"),
]
for name, count, digest in EXPECTED:
    lines = (TABLES / name).read_text(encoding="ascii").splitlines()
    entries = [re.fullmatch(r'"([a-z]+)",', line) for line in lines if not line.startswith("//")]
    if len(entries) != count or not all(entries):
        raise SystemExit(f"{name}: invalid list syntax or length")
    normalized = "".join(entry[1] + "\n" for entry in entries)
    if hashlib.sha256(normalized.encode("ascii")).hexdigest() != digest:
        raise SystemExit(f"{name}: entries differ from pinned dictionary")
