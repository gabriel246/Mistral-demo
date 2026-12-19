#!/usr/bin/env python3
"""Builds the ROM, resolves symbol addresses, substitutes them into a test
script template and runs the headless mGBA harness.

Usage: python3 tools/run_test.py tools/tests/full.txt [outdir]

Template tokens: @G_DBG@ @P_LIVES@ @P_INVULN@ @G_PAUSED@ @B_HP@ @B_POD0@ @B_POD1@
Script line format: <frame> <keys_hex> <cmd> <arg> [n]
  cmd: shot <name> | dump <addr> <nwords> | poke <addr> <value> | poke16 <addr> <value> | nop
Key bits: A=1 B=2 SELECT=4 START=8 RIGHT=0x10 LEFT=0x20 UP=0x40 DOWN=0x80 R=0x100 L=0x200
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    script = sys.argv[1]
    outdir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "build", "test")
    os.makedirs(outdir, exist_ok=True)
    os.makedirs(os.path.join(ROOT, "tools", "bin"), exist_ok=True)

    subprocess.run(["make"], cwd=ROOT, check=True)
    harness = os.path.join(ROOT, "tools", "bin", "harness")
    if not os.path.exists(harness) or os.path.getmtime(harness) < os.path.getmtime(
            os.path.join(ROOT, "tools", "harness.c")):
        subprocess.run(["gcc", "-O2", "-o", harness, os.path.join(ROOT, "tools", "harness.c"),
                        "-lmgba"], check=True)

    nm = subprocess.check_output(["arm-none-eabi-nm", "build/nebula-strike.elf"],
                                 cwd=ROOT, text=True)
    syms = {}
    for line in nm.splitlines():
        parts = line.split()
        if len(parts) == 3:
            syms[parts[2]] = int(parts[0], 16)
    player, game, boss = syms["player"], syms["game"], syms["boss"]
    mapping = {
        "@G_DBG@": syms["g_dbg"],
        "@P_LIVES@": player + 12,
        "@P_INVULN@": player + 22,
        "@G_PAUSED@": game + 1,
        "@B_HP@": boss + 14,
        "@B_POD0@": boss + 18,
        "@B_POD1@": boss + 20,
    }
    text = open(script).read()
    for token, value in mapping.items():
        text = text.replace(token, hex(value))
    assert "@" not in text, "unresolved token in script"
    resolved = os.path.join(outdir, "script.txt")
    with open(resolved, "w") as f:
        f.write(text)

    rom = os.path.join(ROOT, "nebula-strike.gba")
    proc = subprocess.run([harness, rom, resolved], cwd=outdir, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out = proc.stdout
    with open(os.path.join(outdir, "run.log"), "w") as f:
        f.write(out)
    for line in out.splitlines():
        if line.startswith(("dump", "shot", "shotfail")):
            print(line)
    bad = out.count("Bad memory")
    illegal = out.lower().count("illegal")
    print(f"bad_stores={bad} illegal={illegal} log={outdir}/run.log")


if __name__ == "__main__":
    main()
