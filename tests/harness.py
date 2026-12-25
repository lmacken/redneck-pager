"""harness.py - builds the game, runs it in the emulator, judges what it said.

What a run says is in lines the headless backend prints (see
engine/pager/pager_headless.c): "hash FRAME TIC STATE PANEL", "state FRAME
key=value ...", "end FRAME ...". A case (cases.py) is a command line and what
has to be true of the result.

Copyright (C) 2026 Luke Macken. GNU General Public License, version 2 or later.
"""
import concurrent.futures
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
ENGINE = ROOT / "engine"
WORK = ROOT / "build/tests"
GOLDEN = TESTS / "golden"

GRP_SHA256 = "363fa67217f3e84acecd8c7715cf514f036774ba511c56e855e46fee97c87725"

CPU_HZ = 580e6
CPI = 1.25              # cycles an instruction, when it hits the caches
MISS = 60               # cycles a miss
# What a frame of the Doom port takes on a Pager against what this model says
# of the same frame (its perf-direct-cache and perf-cache cases, DEMO3 without
# sound): 7.96 ms for 4.605, 9.51 for 5.885. The worse of the two.
DEVICE_PER_MODEL = 7.96 / 4.605
PANEL_MS = 40.0         # a whole picture over the SPI bus, measured there too


class Missing(Exception):
    """Something the tests need is not on this machine."""


# ---- what is needed --------------------------------------------------------------

def enter_box():
    """Starts this program again in the container that tests/setup made, where
    this repository is at the same place as here."""
    if os.environ.get("REDNECK_TESTS_BOX"):
        return
    box = shutil.which("podman") or shutil.which("docker")
    if not box:
        raise Missing("podman or docker (or --here, on a machine that has all of it)")
    made_by = (TESTS / "emu/Containerfile").read_bytes()
    image = "redneck-test:" + hashlib.sha256(made_by).hexdigest()[:12]
    if subprocess.run([box, "image", "inspect", image], capture_output=True).returncode:
        raise Missing("the container the tests run in: tests/setup")
    cmd = [box, "run", "--rm", "--init", "--ulimit", "core=0", "--security-opt", "label=disable",
           "-e", "REDNECK_TESTS_BOX=1", "-v", f"{ROOT}:{ROOT}", "-w", str(ROOT)]
    if not box.endswith("podman"):  # (podman's root is whoever started it)
        cmd += ["--user", f"{os.getuid()}:{os.getgid()}"]
    for var in ("PAGER_SDK", "REDNECK_GRP"):
        if os.environ.get(var):
            p = Path(os.environ[var]).resolve()
            cmd += ["-e", f"{var}={p}", "-v", f"{p}:{p}:ro"]
    sys.stdout.flush()
    os.execv(box, cmd + [image, str(TESTS / "run")] + sys.argv[1:])


def find_grp():
    for p in (os.environ.get("REDNECK_GRP"), ROOT / "data/REDNECK.GRP"):
        if p and Path(p).is_file():
            p = Path(p).resolve()
            if hashlib.sha256(p.read_bytes()).hexdigest() != GRP_SHA256:
                raise Missing(f"{p} is not the demo of 1997")
            return p
    raise Missing("the demo's REDNECK.GRP: tools/get-demo puts it in data/")


def find_cross():
    sdk = Path(os.environ.get("PAGER_SDK", ROOT / "build/openwrt-sdk"))
    for d in sorted(sdk.glob("staging_dir/toolchain-mipsel_24kc_*/bin")):
        gcc = d / "mipsel-openwrt-linux-musl-gcc"
        if gcc.exists():
            os.environ["STAGING_DIR"] = str(sdk / "staging_dir")
            r = subprocess.run([str(gcc), "--version"], capture_output=True, text=True)
            if r.returncode:
                raise Missing("a way to run the compiler. It is a program for x86-64: on another "
                              "machine, install qemu-user-static with binfmt. It said: "
                              + r.stderr.strip()[-300:])
            return f"{d}/mipsel-openwrt-linux-musl-"
    raise Missing("the compiler for the Pager: tests/setup, or PAGER_SDK= an OpenWrt SDK "
                  "(ramips/mt76x8, 24.10)")


def find_qemu():
    for p in (os.environ.get("QEMU_MIPSEL"), shutil.which("qemu-mipsel")):
        if p and Path(p).exists():
            r = subprocess.run([str(p), "--help"], capture_output=True, text=True)
            if "-plugin" in r.stdout:
                return str(p)
    raise Missing("qemu-mipsel, built with plugins: QEMU_MIPSEL=")


def build(cross, only=()):
    """All the builds side by side; returns what failed."""
    n = os.cpu_count()
    j = f"-j{max(2, n // 2)}"
    mk = ["make", "-s", j, "-C", str(ENGINE), "-f", "Makefile.pager"]
    todo = {"pager": mk + [f"CROSS={cross}"],       # (and headless, of the same objects)
            "host": mk + ["HOST=1"],
            "asan": mk + ["HOST=1", "SANITIZE=address,undefined"]}
    failed = {}
    WORK.mkdir(parents=True, exist_ok=True)
    todo = {name: cmd for name, cmd in todo.items() if not only or name in only}
    with concurrent.futures.ThreadPoolExecutor(max(1, min(4, n // 2))) as pool:
        for name, r in zip(todo, pool.map(
                lambda cmd: subprocess.run(cmd, capture_output=True, text=True), todo.values())):
            if r.returncode:
                failed[name] = r.stderr
    qemu_inc = Path(find_qemu()).parent.parent / "include"
    so = WORK / "insncount.so"
    src = TESTS / "emu/insncount.c"
    if not so.exists() or so.stat().st_mtime < src.stat().st_mtime:
        r = subprocess.run(["gcc", "-O2", "-shared", "-fPIC", f"-I{qemu_inc}",
                            "-o", str(so), str(src)], capture_output=True, text=True)
        if r.returncode:
            failed["insncount"] = r.stderr
    return failed


# ---- a run ------------------------------------------------------------------------

class Run:
    """What came out of one start of the game."""

    def __init__(self, dir, code, out, seconds):
        self.dir, self.code, self.out, self.seconds = dir, code, out, seconds
        self.states, self.hashes, self.end = {}, [], None
        for line in out.splitlines():
            p = line.split()
            if len(p) > 2 and p[0] in ("state", "end") and p[1].isdigit():
                s = dict(kv.split("=", 1) for kv in p[2:] if "=" in kv)
                s = {k: int(v) if re.fullmatch(r"-?\d+", v) else v for k, v in s.items()}
                if p[0] == "state":
                    self.states[int(p[1])] = s
                else:
                    self.end = s
                    self.end["frame"] = int(p[1])
            elif len(p) == 5 and p[0] == "hash":
                self.hashes.append(line)

    def at(self, frame):
        """The state at a frame, or the last one before it."""
        return self.states[max(f for f in self.states if f <= frame)]

    def frames(self):
        """(instructions, data misses, instruction misses) for each frame."""
        rows, start = [], None
        for line in (self.dir / "insns.txt").read_text().splitlines():
            p = line.split()
            if p[0] != "m":
                continue
            v = [int(x) for x in p[2:]]
            if p[1] == "1":
                start = v
            elif p[1] == "2" and start:
                rows.append((v[0], [b - a for a, b in zip(start[1:], v[1:])]))
        return rows

    def wav(self):
        d = (self.dir / "sound.wav").read_bytes()
        return struct.unpack(f"<{(len(d) - 44) // 2}h", d[44:])


def model_ms(insns, dmiss, imiss):
    return (insns * CPI + (dmiss + imiss) * MISS) / CPU_HZ * 1000


class Lab:
    def __init__(self, grp, qemu, sdk):
        self.grp, self.qemu, self.sdk = grp, qemu, sdk

    def run(self, name, args, where="headless", count=None, timeout=100, setup=None, keep=False):
        d = WORK / "run" / name / where
        if d.exists() and not keep:
            shutil.rmtree(d)
        d.mkdir(parents=True, exist_ok=True)
        if not (d / "REDNECK.GRP").exists():
            (d / "REDNECK.GRP").symlink_to(self.grp)
        if setup:
            setup(d)
        exe = str(ENGINE / "build" / where / "redneck")
        env = dict(os.environ)
        argv = [exe]
        if where in ("headless", "pager"):
            argv = [self.qemu, "-cpu", "24KEc"]
            if count is not None:
                argv += ["-plugin", f"{WORK}/insncount.so,out={d}/insns.txt" +
                         (",cache=1" if count == "cache" else "")]
                args = args + ["--marks"]
            argv.append(exe)
        elif where == "asan":
            env["ASAN_OPTIONS"] = "detect_leaks=0:halt_on_error=0"
            env["UBSAN_OPTIONS"] = "print_stacktrace=1"
        t = time.time()
        try:
            r = subprocess.run(argv + args, cwd=d, env=env, timeout=timeout,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            code, out = r.returncode, r.stdout
        except subprocess.TimeoutExpired as e:
            code, out = "timeout", e.stdout or b""
        out = out.decode("latin-1")
        (d / "log").write_text(out)
        return Run(d, code, out, time.time() - t)


# ---- golden -------------------------------------------------------------------------

class Golden:
    """What earlier runs said: text files, and numbers in metrics.json."""

    def __init__(self, bless):
        self.bless = bless
        self.metrics_file = GOLDEN / "metrics.json"
        self.metrics = json.loads(self.metrics_file.read_text()) \
            if self.metrics_file.exists() else {}

    def text(self, name, hashes, every):
        """The hash lines of a run (one a frame): the golden file has each
        EVERYth, to say where a run goes wrong, and one sum of them all."""
        f = GOLDEN / f"{name}.txt"
        rows = [h.split() for h in hashes]
        both = [hashlib.sha256(" ".join(r[i] for r in rows).encode()).hexdigest()[:16] for i in (3, 4)]
        got = [h for h, r in zip(hashes, rows) if int(r[1]) % every == 0]
        got.append(f"all {len(rows)} frames {both[0]} {both[1]}")
        got = "\n".join(got) + "\n"
        if self.bless:
            f.write_text(got)
            return []
        if not f.exists():
            return [f"no golden/{f.name}: look at the result, then --bless"]
        want = f.read_text().splitlines()
        got = got.splitlines()
        if want == got:
            return []
        for w, g in zip(want, got):
            if w != g:
                what = "the state of the game" if w.split()[3:4] != g.split()[3:4] else "the picture"
                if w.startswith("all") and g.startswith("all"):
                    return [f"{what} is not what it was in frames between those listed: "
                            f"{w!r} is now {g!r}"]
                return [f"{what} is not what it was, first at frame {w.split()[1]}: "
                        f"{w!r} is now {g!r}"]
        return [f"{len(got)} lines where there were {len(want)}"]

    def metric(self, name, got, tolerance):
        if self.bless:
            self.metrics[name] = got
            return []
        if name not in self.metrics:
            return [f"no {name} in golden/metrics.json: --bless"]
        want = self.metrics[name]
        if abs(got - want) > abs(want) * tolerance:
            change = f"{(got / want - 1) * 100:+.1f}%, " if want else ""
            return [f"{name}: {got} was {want} ({change}allowed {tolerance * 100:.1f}%)"]
        return []

    def save(self):
        if self.bless:
            self.metrics_file.write_text(json.dumps(self.metrics, indent=1, sort_keys=True) + "\n")


# ---- running cases ----------------------------------------------------------------------

def run_cases(cases, lab, golden, jobs):
    """Yields (case, problems, notes, seconds) as each one is done."""
    def one(case):
        t = time.time()
        notes = []
        try:
            problems = case.func(lab, golden, notes) or []
        except Exception as e:      # a broken test is a failed test
            problems = [f"{type(e).__name__}: {e}"]
        return case, problems, notes, time.time() - t

    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        # the long ones first, so that they do not end up alone
        futures = [pool.submit(one, c) for c in sorted(cases, key=lambda c: -c.cost)]
        for f in concurrent.futures.as_completed(futures):
            yield f.result()
