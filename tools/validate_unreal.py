#!/usr/bin/env python3
"""Dependency-free structural checks; not an Unreal compile or gameplay test."""
from pathlib import Path
import json
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
UE = ROOT / "Unreal"
errors = []

def require(condition, message):
    if not condition:
        errors.append(message)

def read(path):
    full = UE / path
    require(full.is_file(), f"Missing: {path}")
    return full.read_text(encoding="utf-8") if full.is_file() else ""

project_text = read("AnimeLife.uproject")
try:
    project = json.loads(project_text)
    require(any(m.get("Name") == "AnimeLife" for m in project["Modules"]), "AnimeLife module missing")
except (ValueError, KeyError) as exc:
    errors.append(f"Invalid .uproject: {exc}")

modules = {
    "AnimeLifeCharacter": ["ServerInteract", "ServerSetSprinting", "ClientInteractionFeedback"],
    "AnimeLifeGameMode": ["SavePlayer", "LoadPlayer", "SaveOnlinePlayers"],
    "AnimeLifeNPC": ["ChooseDestination"],
    "AnimeLifeWorldState": ["TimeOfDay", "DayNumber"],
    "AnimeLifeInteractionSpot": ["EAnimeLifeSpotType"],
    "AnimeLifeSaveGame": ["SchemaVersion", "Coins"],
}
for module, symbols in modules.items():
    header = read(f"Source/AnimeLife/{module}.h")
    implementation = read(f"Source/AnimeLife/{module}.cpp")
    for symbol in symbols:
        require(symbol in header, f"{module}.h lacks {symbol}")
        require(symbol in implementation or module == "AnimeLifeSaveGame" or symbol == "EAnimeLifeSpotType",
                f"{module}.cpp lacks {symbol}")
    require(f'#include "{module}.h"' in implementation, f"{module}.cpp missing own header")

engine = read("Config/DefaultEngine.ini")
inputs = read("Config/DefaultInput.ini")
require("GlobalDefaultGameMode=/Script/AnimeLife.AnimeLifeGameMode" in engine, "Game mode config missing")
for action in ("Interact", "Sprint", "Jump"):
    require(f'ActionName="{action}"' in inputs, f"Missing input: {action}")
for axis in ("MoveForward", "MoveRight", "Turn", "LookUp"):
    require(f'AxisName="{axis}"' in inputs, f"Missing axis: {axis}")

for target in ("AnimeLife.Target.cs", "AnimeLifeEditor.Target.cs", "AnimeLifeServer.Target.cs"):
    require("ExtraModuleNames.Add(\"AnimeLife\")" in read(f"Source/{target}"), f"Module not registered in {target}")

if errors:
    for error in errors:
        print(f"FAIL: {error}", file=sys.stderr)
    sys.exit(1)
print(f"PASS: Unreal project structure and {len(modules)} C++ classes verified (not compiled).")
