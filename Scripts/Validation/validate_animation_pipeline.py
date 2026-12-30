#!/usr/bin/env python3
"""Static contract checks for Quiet Atlas terrain-aware animation hooks.

This does not replace UnrealHeaderTool, C++ compilation, or PIE testing.
"""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]

CHECKS = {
    "footstep notify header": (
        "Source/QuietAtlas/Public/Animation/AnimNotify_QuietAtlasFootstep.h",
        ["UAnimNotify_QuietAtlasFootstep", "EQuietAtlasFoot Foot"],
    ),
    "footstep notify implementation": (
        "Source/QuietAtlas/Private/Animation/AnimNotify_QuietAtlasFootstep.cpp",
        ["RegisterFootstep(Foot)", "MeshComp->GetOwner()"],
    ),
    "surface contact delegate": (
        "Source/QuietAtlas/Public/Environment/FootstepSurfaceComponent.h",
        ["OnFootstepContact", "GetMudWetness", "MudWetnessDryingPerSecond"],
    ),
    "terrain response": (
        "Source/QuietAtlas/Private/Environment/FootstepSurfaceComponent.cpp",
        [
            "case SurfaceType1:",
            "case SurfaceType2:",
            "case SurfaceType3:",
            "Response.FadeDelay = 210.0f;",
            "Response.FadeDelay = 12.0f;",
            'TEXT("MudAmount")',
            'TEXT("MudWetness")',
        ],
    ),
    "wind gust source": (
        "Source/QuietAtlas/Private/Environment/QuietAtlasWindSubsystem.cpp",
        ["FMath::PerlinNoise1D", "TargetWindGustStrength", "WindGustStrength"],
    ),
    "animation data": (
        "Source/QuietAtlas/Public/Animation/QuietAtlasAnimInstance.h",
        ["GaitStrideMultiplier", "GaitPlayRateMultiplier", "WindGustStrength", "MudWetness"],
    ),
    "animation data update": (
        "Source/QuietAtlas/Private/Animation/QuietAtlasAnimInstance.cpp",
        ["GetMovementSpeedMultiplier()", "GetStrideLengthMultiplier()", "GetWindGustStrength()"],
    ),
    "hair secondary bones": (
        "Scripts/Blender/create_elian_raven.py",
        ['"hair_01"', '"hair_02"', '"hair_03"'],
    ),
    "physical surface configuration": (
        "Config/DefaultEngine.ini",
        ["DeepMud", "WetSoil", "DrySoil", "Sand", "LooseGravel"],
    ),
    "prototype terrain test course": (
        "Scripts/Editor/build_mehdasht_prototype.py",
        ["create_ground_physical_materials", "Ground Test - ", "phys_material=patch_physics"],
    ),
}

failures = []
for label, (relative_path, required_fragments) in CHECKS.items():
    path = ROOT / relative_path
    if not path.is_file():
        failures.append(f"{label}: missing file {relative_path}")
        continue

    content = path.read_text(encoding="utf-8")
    missing = [fragment for fragment in required_fragments if fragment not in content]
    if missing:
        failures.append(f"{label}: missing {missing}")

if failures:
    print("Animation/terrain contract validation failed:")
    for failure in failures:
        print(f" - {failure}")
    sys.exit(1)

print(f"Animation/terrain contract validation passed ({len(CHECKS)} checks).")
