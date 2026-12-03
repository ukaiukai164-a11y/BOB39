"""Compare the ordinary Feather 2.9.1 Linux restore wizard with the public account oracle.

Run: python3 tests/reference/feather_gui.py /path/to/verified/feather-2.9.1
Requires Xvfb/xvfb-run, xauth, xdotool, xclip, unshare, and account_oracle.py's
Python dependencies. The wrapper creates its own empty X11 display and isolated
network namespace. Only the six pinned public fixtures are accepted as inputs.
"""

import hashlib
import json
import os
import socket
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from account_oracle import public_polyseed_cases

FEATHER_SHA256 = "f39b490eb309e2a3b6919d55cf32dd346f58fb51e039b1c09433801e7e5f20db"


def xdotool(*args):
    return subprocess.check_output(["xdotool", *map(str, args)], text=True, timeout=5).strip()


def window(title):
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        result = subprocess.run(["xdotool", "search", "--onlyvisible", "--name", ".*"], capture_output=True, text=True)
        if result.returncode not in (0, 1):
            raise RuntimeError("X11 window search failed")
        for wid in result.stdout.splitlines():
            name = subprocess.run(["xdotool", "getwindowname", wid], capture_output=True, text=True)
            if name.returncode == 0 and name.stdout.strip() == title:
                return wid
        time.sleep(0.1)
    raise RuntimeError(f"GUI did not reach {title!r}")


def click(wid, x, y):
    xdotool("mousemove", "--window", wid, x, y, "click", 1)
    time.sleep(0.2)


def select_label(wid, y):
    xdotool("mousemove", "--window", wid, 70, y, "click", "--repeat", 2, "--delay", 60, 1)
    return subprocess.check_output(["xclip", "-selection", "primary", "-out"], timeout=3)


def restore(executable, case, folder):
    for name in ("config/feather", "cache", "data", "wallets", "runtime", "home"):
        (folder / name).mkdir(mode=0o700, parents=True)
    config = {"firstRun": False, "offlineMode": True, "disableLogging": True,
              "walletDirectory": str(folder / "wallets"), "useLocalTor": True, "showTrayIcon": False}
    (folder / "config/feather/settings.json").write_text(json.dumps(config))
    env = dict(PATH=os.environ["PATH"], DISPLAY=os.environ["DISPLAY"], XAUTHORITY=os.environ["XAUTHORITY"],
               LC_ALL="C.UTF-8", HOME=str(folder / "home"), XDG_CONFIG_HOME=str(folder / "config"),
               XDG_DATA_HOME=str(folder / "data"), XDG_CACHE_HOME=str(folder / "cache"),
               XDG_RUNTIME_DIR=str(folder / "runtime"), QT_STYLE_OVERRIDE="Fusion",
               DBUS_SESSION_BUS_ADDRESS="unix:path=/nonexistent")
    # Send input only over this test display's private clipboard. Discard wallet logs.
    clip = subprocess.Popen(["xclip", "-selection", "clipboard", "-in", "-quiet"], stdin=subprocess.PIPE,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    app = subprocess.Popen([executable, "--quiet"], env=env, cwd=folder, stdin=subprocess.DEVNULL,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        wizard = window("Welcome to Feather Wallet")
        geometry = dict(line.split("=", 1) for line in xdotool("getwindowgeometry", "--shell", wizard).splitlines())
        if (geometry["WIDTH"], geometry["HEIGHT"]) != ("538", "549"):
            raise RuntimeError("Unexpected wizard layout; use the documented manual procedure")
        xdotool("windowfocus", "--sync", wizard)
        # Welcome -> Restore wallet from… Seed -> Next; 16-word Polyseed is the default.
        click(wizard, 195, 150)
        click(wizard, 490, 527)
        click(wizard, 210, 194)
        clip.stdin.write(case.phrase.encode("ascii"))
        clip.stdin.close()
        time.sleep(0.2)
        xdotool("key", "ctrl+v")
        time.sleep(0.2)
        click(wizard, 60, 250)  # Dismiss completion by clicking the wizard banner.
        # Seed -> Wallet file (default name) -> wallet-file password (empty test password) -> Create/Open.
        for _ in range(3):
            click(wizard, 490, 527)
        main = window("wallet_1 (#0) - Feather")
        xdotool("windowfocus", "--sync", main)
        click(main, 55, 10)  # Wallet menu, then its Keys item.
        xdotool("key", "Down", "Down", "Down", "Down", "Down", "Down", "Return")
        password = window("Password required")
        xdotool("windowfocus", "--sync", password, "key", "Return")
        keys = window("Keys")
        for y, label, expected in ((115, "primary address", case.address),
                                   (180, "secret spend key", case.spend), (250, "secret view key", case.view)):
            if select_label(keys, y) != expected.encode("ascii"):
                raise ValueError(f"{case.name}: GUI {label} mismatch")
        print(f"{case.name}: primary address, secret spend key, secret view key PASS", flush=True)
    finally:
        for process in (app, clip):
            process.terminate()
            process.wait(timeout=5)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: feather_gui.py /path/to/feather-2.9.1")
    executable = Path(sys.argv[1]).resolve()
    with executable.open("rb") as binary:
        if hashlib.file_digest(binary, "sha256").hexdigest() != FEATHER_SHA256:
            raise SystemExit("Expected the signed Feather 2.9.1 Linux x86_64 release executable")
    # Start a new display even if the caller already has a desktop. The environment
    # marker carries the parent's namespace ID; verify isolation before clipboard I/O.
    netns = os.readlink("/proc/self/ns/net")
    if os.environ.get("BOB39_FEATHER_PARENT_NETNS") is None:
        env = {"PATH": os.environ["PATH"], "LC_ALL": "C.UTF-8", "BOB39_FEATHER_PARENT_NETNS": netns}
        command = ["unshare", "-Ucn", "xvfb-run", "-a", "-s", "-screen 0 1280x1024x24 -nolisten tcp",
                   sys.executable, str(Path(__file__).resolve()), str(executable)]
        subprocess.run(command, env=env, check=True)
        return
    if netns == os.environ["BOB39_FEATHER_PARENT_NETNS"] or {name for _, name in socket.if_nameindex()} != {"lo"}:
        raise RuntimeError("Expected a private network namespace")
    for case in public_polyseed_cases():
        with tempfile.TemporaryDirectory() as folder:
            restore(executable, case, Path(folder))


if __name__ == "__main__":
    main()
