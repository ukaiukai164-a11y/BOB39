"""TC-POL-06: exercise a complete Monero wallet CLI using public fixtures only."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

from account_oracle import public_polyseed_cases


AMBIGUOUS = {"poly-zero-epoch", "poly-default-ambiguous"}
PASSWORD = "public-test-wallet"
COLOR = re.compile(r"\x1b\[[0-9;]*m")


def check_case(binary, case, directory, key_control):
    wallet = directory / "wallet"
    password = directory / "password"
    password.write_text(PASSWORD, encoding="ascii")
    password.chmod(0o600)
    common = [binary, "--offline", "--config-file", os.devnull,
              "--shared-ringdb-dir", str(directory / "ringdb"), "--log-file", os.devnull,
              "--password-file", str(password), "--max-concurrency", "1",
              "--mnemonic-language", "English"]

    def invoke(args, replies):
        # Capture the wallet's secret-bearing display. Report only fixture IDs and verdicts.
        result = subprocess.run(common + args, input=replies, cwd=directory, text=True,
                                env={"LANG": "C", "HOME": str(directory), "PATH": os.defpath},
                                capture_output=True, timeout=90)
        return result.returncode, COLOR.sub("", result.stdout + result.stderr)

    if key_control:
        # The input here is already a spend key. This validates the account oracle only.
        args = ["--generate-from-spend-key", str(wallet), "--restore-height", "0"]
        replies = case.spend + "\n"
    else:
        args = ["--restore-deterministic-wallet", "--generate-new-wallet", str(wallet)]
        replies = case.phrase + "\n\n"  # mnemonic and empty offset
        if case.name == "poly-max-last":
            replies += "y\n"  # keep the future scan height if prompted about the 2107 birthday
    status, display = invoke(args + ["address"], replies)
    if not key_control and case.name in AMBIGUOUS:
        if (status != 1 or "Mnemonic seed failed verification" not in display or
                (directory / "wallet.keys").exists() or wallet.exists()):
            raise ValueError(f"{case.name}: expected mnemonic verification failure before wallet creation")
        print(f"{case.name}: rejected at mnemonic verification")
        return
    if status or f"Generated new wallet: {case.address}" not in display or not wallet.is_file():
        raise ValueError(f"{case.name}: restoration or primary mainnet address mismatch")
    if not key_control and case.name == "poly-max-last" and "Still apply restore height?" in display:
        print(f"{case.name}: confirmed future restore height")

    for command, expected in (("spendkey", case.spend), ("viewkey", case.view)):
        status, display = invoke(["--wallet-file", str(wallet), command], PASSWORD + "\n")
        if status or re.findall(r"\bsecret: ([0-9a-f]{64})\b", display) != [expected]:
            raise ValueError(f"{case.name}: reopened wallet {command} mismatch")
    print(f"{case.name}: primary mainnet address and both private keys match")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wallet_cli", type=Path)
    parser.add_argument("--key-import-control", action="store_true",
                        help="validate only the independent account values via spend-key import")
    args = parser.parse_args()
    binary = str(args.wallet_cli.resolve(strict=True))
    print("Spend-key import control" if args.key_import_control else "Direct 16-word mnemonic restore")
    for case in public_polyseed_cases():
        with tempfile.TemporaryDirectory(prefix="bob39-public-wallet-") as tmp:
            check_case(binary, case, Path(tmp), args.key_import_control)


if __name__ == "__main__":
    main()
