#!/usr/bin/env python3
"""Compile and execute the production C++ rules with an ordinary C++ compiler."""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
compiler = shlex.split(os.environ.get("CXX", "c++"))

with tempfile.TemporaryDirectory(prefix="anime-life-rules-") as working:
    executable = Path(working) / ("life_rules_test.exe" if os.name == "nt" else "life_rules_test")
    subprocess.run([
        *compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
        "-I", str(ROOT / "Unreal/Source/AnimeLife"),
        str(ROOT / "tests/life_rules_test.cpp"), "-o", str(executable)
    ], check=True)
    subprocess.run([str(executable)], check=True)
