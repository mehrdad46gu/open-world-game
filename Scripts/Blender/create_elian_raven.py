#!/usr/bin/env python3
"""Build Elian Raven, the protagonist of The Quiet Atlas.

Run inside Blender 4.5 LTS with MPFB 2.x installed:
    blender --background --python create_elian_raven.py

The script installs required CC0 MakeHuman asset packs, creates a female adult
base mesh, adds a game-engine rig, equips face/hair/clothing assets, creates
custom coat and field equipment meshes, renders a studio preview, and exports
editable Blender source plus FBX for Unreal Engine.
"""
from __future__ import annotations

import bpy
import addon_utils
import importlib
import json
import math
import os
import shutil
import sys
import time
import urllib.request
import zipfile
from pathlib import Path
from mathutils import Vector

PROJECT_ROOT = Path(os.environ.get("QUIET_ATLAS_ROOT", Path(__file__).resolve().parents[2])).resolve()
OUTPUT_DIR = Path(os.environ.get("ELIAN_OUTPUT_DIR", PROJECT_ROOT / "Build" / "ElianRaven")).resolve()
ASSET_PACK_DIR = Path(os.environ.get("MPFB_ASSET_PACK_DIR", Path.home() / ".cache" / "quiet_atlas" / "elian_asset_packs")).resolve()
MPFB_SOURCE_ROOT = os.environ.get("MPFB_SOURCE_ROOT", "")
BLENDER_MIN = (4, 2, 0)

PACKS = {
    "makehuman_system_assets": "https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip",
    "shirts01": "https://files.makehumancommunity.org/asset_packs/shirts01/shirts01_cc0.zip",
    "pants01": "https://files.makehumancommunity.org/asset_packs/pants01/pants01_cc0.zip",
    "shoes01": "https://files.makehumancommunity.org/asset_packs/shoes01/shoes01_cc0.zip",
    "skins01": "https://files.makehumancommunity.org/asset_packs/skins01/skins01_cc0.zip",
}

CHARACTER = {
    "name": "Elian Raven",
    "age_years": 23,
    "role": "Explorer and field-history recorder",
    "hair": "Dark brown tied-back ponytail",
    "eyes": "Natural brown",
    "palette": {
        "coat": (0.035, 0.105, 0.075, 1.0),
        "coat_trim": (0.16, 0.095, 0.045, 1.0),
        "sweater": (0.20, 0.23, 0.17, 1.0),
        "trousers": (0.13, 0.12, 0.095, 1.0),
        "leather": (0.12, 0.055, 0.025, 1.0),
        "brass": (0.48, 0.31, 0.095, 1.0),
        "paper": (0.66, 0.56, 0.38, 1.0),
        "hair": (0.075, 0.035, 0.018, 1.0),
    },
}


def log(message: str) -> None:
    print(f"[ELIAN] {message}", flush=True)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise RuntimeError(message)


def discover_mpfb_symbol(suffix: str, symbol: str):
    for module_name in list(sys.modules.keys()):
        if module_name.endswith(suffix):
            module = importlib.import_module(module_name)
            if hasattr(module, symbol):
                return getattr(module, symbol)
    raise RuntimeError(f"MPFB service not loaded: {suffix}.{symbol}")


def enable_mpfb() -> None:
    if MPFB_SOURCE_ROOT:
        source_root_path = Path(MPFB_SOURCE_ROOT).resolve()
        source_root = str(source_root_path)
        if source_root not in sys.path:
            sys.path.insert(0, source_root)
        try:
            repos = bpy.context.preferences.extensions.repos
            user_repo = next((repo for repo in repos if repo.module == "user_default"), None)
            if user_repo is None:
                config_dir = Path(bpy.utils.user_resource("CONFIG"))
                extension_dir = config_dir.parent / "extensions" / "user_default"
                extension_dir.mkdir(parents=True, exist_ok=True)
                bpy.ops.preferences.extension_repo_add(
                    name="user_default",
                    type="LOCAL",
                    use_custom_directory=True,
                    custom_directory=str(extension_dir),
                )
                repos = bpy.context.preferences.extensions.repos
                user_repo = next((repo for repo in repos if repo.module == "user_default"), None)
            if user_repo is not None:
                package_source = source_root_path / "mpfb"
                package_target = Path(user_repo.directory) / "mpfb"
                if package_source.is_dir() and package_source.resolve() != package_target.resolve():
                    shutil.copytree(package_source, package_target, dirs_exist_ok=True)
                try:
                    bpy.utils.refresh_script_paths()
                except Exception:
                    pass
                try:
                    addon_utils.modules_refresh()
                except Exception:
                    pass
        except Exception as exc:
            log(f"Could not prepare Blender's local extension repository automatically: {exc}")

    candidates = ("bl_ext.user_default.mpfb", "bl_ext.blender_org.mpfb", "mpfb")
    last_error = None
    for module_name in candidates:
        try:
            addon_utils.enable(module_name, default_set=True, persistent=False)
            log(f"Enabled MPFB module: {module_name}")
            break
        except Exception as exc:
            last_error = exc
    else:
        raise RuntimeError(
            "MPFB could not be enabled. Install MPFB 2.x in Blender 4.2+ or set MPFB_SOURCE_ROOT. "
            f"Last error: {last_error}"
        )
    discover_mpfb_symbol("mpfb.services.humanservice", "HumanService")


def get_services():
    return {
        "HumanService": discover_mpfb_symbol("mpfb.services.humanservice", "HumanService"),
        "TargetService": discover_mpfb_symbol("mpfb.services.targetservice", "TargetService"),
        "AssetService": discover_mpfb_symbol("mpfb.services.assetservice", "AssetService"),
        "LocationService": discover_mpfb_symbol("mpfb.services.locationservice", "LocationService"),
        "ExportService": discover_mpfb_symbol("mpfb.services.exportservice", "ExportService"),
        "FaceService": discover_mpfb_symbol("mpfb.services.faceservice", "FaceService"),
    }


def download_file(url: str, destination: Path) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.exists() and destination.stat().st_size > 1024:
        log(f"Using cached asset pack: {destination.name}")
        return
    request = urllib.request.Request(url, headers={"User-Agent": "QuietAtlas-CharacterBuilder/1.0"})
    log(f"Downloading asset pack: {destination.name}")
    with urllib.request.urlopen(request, timeout=120) as response, destination.open("wb") as output:
        total = int(response.headers.get("Content-Length", "0") or 0)
        downloaded = 0
        while True:
            chunk = response.read(1024 * 1024)
            if not chunk:
                break
            output.write(chunk)
            downloaded += len(chunk)
        log(f"Downloaded {destination.name}: {downloaded:,} bytes (server size {total:,})")
    require(zipfile.is_zipfile(destination), f"Downloaded asset pack is not a valid ZIP: {destination}")


def install_asset_packs(services: dict) -> None:
    AssetService = services["AssetService"]
    LocationService = services["LocationService"]
    ASSET_PACK_DIR.mkdir(parents=True, exist_ok=True)
    user_data = LocationService.get_user_data()
    Path(user_data).mkdir(parents=True, exist_ok=True)
    AssetService.rescan_pack_metadata()
    installed = set(AssetService.get_pack_names())
    for pack_name, url in PACKS.items():
        if pack_name in installed:
            log(f"Asset pack already installed: {pack_name}")
            continue
        archive = ASSET_PACK_DIR / f"{pack_name}_cc0.zip"
        download_file(url, archive)
        success, error_status, was_fixed, details = AssetService.install_asset_pack_zip(str(archive), user_data, "BLOCK")
        require(success, f"Could not install asset pack {pack_name}: {error_status}")
        log(f"Installed {pack_name}; fixed={was_fixed}; details={details}")
        AssetService.rescan_pack_metadata()
        installed = set(AssetService.get_pack_names())
    for subdir, extension in (
        ("skins", "mhmat"), ("eyes", "mhclo"), ("eyebrows", "mhclo"),
        ("eyelashes", "mhclo"), ("teeth", "mhclo"), ("tongue", "mhclo"),
        ("hair", "mhclo"), ("clothes", "mhclo"),
    ):
        AssetService.update_asset_list(asset_subdir=subdir, asset_type=extension)




def install_face_units(services: dict) -> bool:
    """Install optional ARKit face-unit target files into MPFB's target search tree."""
    archive = ASSET_PACK_DIR / "faceunits01.zip"
    target_root = Path(services["LocationService"].get_mpfb_data("targets")) / "faceunits01"

    try:
        download_file("https://files.makehumancommunity.org/functional/faceunits01.zip", archive)
        with zipfile.ZipFile(archive, "r") as pack:
            target_members = [
                member for member in pack.namelist()
                if not member.endswith("/")
                and (member.lower().endswith(".target") or member.lower().endswith(".target.gz"))
            ]
            if len(target_members) < 40:
                log(f"FaceUnits pack contains only {len(target_members)} target files; skipping facial blendshapes")
                return False

            target_root.mkdir(parents=True, exist_ok=True)
            written = 0
            for member in target_members:
                filename = Path(member).name
                if not filename or filename in {".", ".."}:
                    continue
                destination = target_root / filename
                with pack.open(member, "r") as source_file, destination.open("wb") as target_file:
                    shutil.copyfileobj(source_file, target_file)
                written += 1

            log(f"Installed {written} ARKit face-unit targets into {target_root}")
            return written >= 40
    except Exception as exc:
        log(f"Optional ARKit FaceUnits pack unavailable; facial blendshapes will be skipped: {exc}")
        return False


def resolve_asset(AssetService, filename: str, subdir: str, required: bool = True) -> str | None:
    path = AssetService.find_asset_absolute_path(filename, asset_subdir=subdir)
    if required:
        require(path is not None and os.path.isfile(path), f"Required MPFB asset not found: {subdir}/{filename}")
    return path


def read_mhclo_uuid(mhclo_path: str) -> str:
    """Read the stable MHCLO UUID used by MPFB alternative-material lookup."""
    with open(mhclo_path, "r", encoding="utf-8", errors="replace") as asset_file:
        for line in asset_file:
            parts = line.strip().split()
            if len(parts) >= 2 and parts[0].lower() == "uuid":
                return parts[1]
    raise RuntimeError(f"MHCLO asset has no UUID: {mhclo_path}")


def create_material(name: str, color, roughness: float = 0.62, metallic: float = 0.0,
                    noise_scale: float = 115.0, bump_strength: float = 0.08) -> bpy.types.Material:
    material = bpy.data.materials.new(name)
    material.diffuse_color = color
    material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    nodes.clear()
    output = nodes.new("ShaderNodeOutputMaterial")
    output.location = (520, 20)
    shader = nodes.new("ShaderNodeBsdfPrincipled")
    shader.location = (260, 20)
    shader.inputs["Base Color"].default_value = color
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    if "Subsurface Weight" in shader.inputs:
        shader.inputs["Subsurface Weight"].default_value = 0.025
    elif "Subsurface" in shader.inputs:
        shader.inputs["Subsurface"].default_value = 0.025
    noise = nodes.new("ShaderNodeTexNoise")
    noise.location = (-500, -120)
    noise.inputs["Scale"].default_value = noise_scale
    noise.inputs["Detail"].default_value = 2.0
    noise.inputs["Roughness"].default_value = 0.72
    bump = nodes.new("ShaderNodeBump")
    bump.location = (20, -110)
    bump.inputs["Strength"].default_value = bump_strength
    bump.inputs["Distance"].default_value = 0.012
    links.new(noise.outputs["Fac"], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    links.new(shader.outputs["BSDF"], output.inputs["Surface"])
    return material


def tint_material(material: bpy.types.Material, color, factor: float = 0.34) -> None:
    if material is None:
        return
    material.diffuse_color = color
    if not material.use_nodes or material.node_tree is None:
        return
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    shader = next((node for node in nodes if node.type == "BSDF_PRINCIPLED"), None)
    if shader is None:
        return
    base = shader.inputs.get("Base Color")
    if base is None:
        return
    if base.is_linked:
        source = base.links[0].from_socket
        mix = nodes.new("ShaderNodeMixRGB")
        mix.blend_type = "MULTIPLY"
        mix.inputs["Fac"].default_value = factor
        mix.inputs["Color2"].default_value = color
        mix.location = (source.node.location.x + 220, source.node.location.y - 100)
        links.new(source, mix.inputs["Color1"])
        for link in list(base.links):
            links.remove(link)
        links.new(mix.outputs["Color"], base)
    else:
        base.default_value = color


def tint_object(obj: bpy.types.Object, color, factor: float = 0.34) -> None:
    if obj is None:
        return
    for slot in obj.material_slots:
        if slot.material:
            tint_material(slot.material, color, factor)



def assign_single_material(
    obj: bpy.types.Object,
    name: str,
    color,
    roughness: float,
    noise_scale: float,
    bump_strength: float,
) -> None:
    """Create and immediately attach project-owned PBR cloth/leather material.

    MPFB may purge orphaned zero-user materials while loading subsequent assets,
    so the material must be created after the target garment is loaded.
    """
    if obj is None or obj.type != "MESH":
        return
    material = create_material(name, color, roughness, 0.0, noise_scale, bump_strength)
    obj.data.materials.clear()
    obj.data.materials.append(material)
    for polygon in obj.data.polygons:
        polygon.material_index = 0


def link_to_character_collection(obj: bpy.types.Object, collection: bpy.types.Collection) -> None:
    for old_collection in list(obj.users_collection):
        old_collection.objects.unlink(obj)
    collection.objects.link(obj)


def armature_mesh_object(name: str, vertices, faces, armature: bpy.types.Object,
                         collection: bpy.types.Collection, material: bpy.types.Material) -> bpy.types.Object:
    mesh = bpy.data.meshes.new(f"{name}_Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.validate(clean_customdata=True)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    obj.parent = armature
    obj.location = (0.0, 0.0, 0.0)
    obj.rotation_euler = (0.0, 0.0, 0.0)
    obj.scale = (1.0, 1.0, 1.0)
    modifier = obj.modifiers.new("Elian_Armature", "ARMATURE")
    modifier.object = armature
    obj.data.materials.append(material)
    for polygon in mesh.polygons:
        polygon.use_smooth = True
    return obj


def set_vertex_weights(obj: bpy.types.Object, mapping: list[dict[str, float]]) -> None:
    groups = {}
    for vertex_index, weights in enumerate(mapping):
        for group_name, weight in weights.items():
            if weight <= 0.0:
                continue
            group = groups.get(group_name)
            if group is None:
                group = obj.vertex_groups.get(group_name) or obj.vertex_groups.new(name=group_name)
                groups[group_name] = group
            group.add([vertex_index], float(weight), "REPLACE")


def torso_weights(z: float, x: float) -> dict[str, float]:
    if z >= 0.39:
        return {"spine_03": 1.0}
    if z >= 0.27:
        t = min(1.0, max(0.0, (0.39 - z) / 0.12))
        return {"spine_03": 0.65 + 0.2 * (1.0 - t), "spine_02": 0.35 - 0.2 * (1.0 - t)}
    if z >= 0.16:
        return {"spine_02": 0.78, "spine_01": 0.22}
    if z >= 0.05:
        return {"spine_01": 0.65, "pelvis": 0.35}
    if z >= -0.07:
        return {"pelvis": 1.0}
    if z >= -0.17:
        return {"pelvis": 0.78, ("thigh_l" if x >= 0 else "thigh_r"): 0.22}
    return {("thigh_l" if x >= 0 else "thigh_r"): 1.0}


def make_coat(armature, collection, palette):
    pelvis_bone = armature.data.bones.get("pelvis")
    require(pelvis_bone is not None, "Game-engine rig has no pelvis bone")
    pelvis_z = float(pelvis_bone.head_local.z)

    # All custom geometry is authored directly in the armature's local space.
    # The generated rig origin is at the character root, while the pelvis bone
    # sits above it. Relative garment heights are converted into armature space
    # by adding the pelvis bone's local height exactly once.
    vertices, faces, weights = [], [], []
    rings = [
        # The collar begins at the clavicle line rather than the neck/head.
        (0.485, 0.166, 0.112), (0.455, 0.180, 0.118),
        (0.405, 0.188, 0.121), (0.285, 0.177, 0.112),
        (0.155, 0.183, 0.112), (0.025, 0.207, 0.126),
        (-0.115, 0.228, 0.137), (-0.285, 0.245, 0.142),
    ]
    angle_count = 72
    angles = [2.0 * math.pi * i / angle_count for i in range(angle_count)]
    # Open the coat at the character's front (-Y), leaving room for the lapels.
    valid = [
        a for a in angles
        if abs(((a - 1.5 * math.pi + math.pi) % (2.0 * math.pi)) - math.pi) >= 0.34
    ]
    ring_starts = []
    for z, rx, ry in rings:
        start = len(vertices)
        ring_starts.append(start)
        for angle in valid:
            x = rx * math.cos(angle)
            y = ry * math.sin(angle) - 0.006
            vertices.append((x, y, pelvis_z + z))
            weights.append(torso_weights(z, x))

    for ring_index in range(len(rings) - 1):
        upper_start = ring_starts[ring_index]
        lower_start = ring_starts[ring_index + 1]
        for j in range(len(valid)):
            next_j = (j + 1) % len(valid)
            angle_gap = (valid[next_j] - valid[j]) % (2.0 * math.pi)
            if angle_gap > (2.0 * math.pi / angle_count) * 1.8:
                continue
            faces.append((
                upper_start + j,
                upper_start + next_j,
                lower_start + next_j,
                lower_start + j,
            ))

    # Build sleeves from the real game-engine arm bones instead of guessed
    # positions. This keeps them aligned if the base mesh proportions change.
    sleeve_specs = (
        ("upperarm_l", 0.066, 0.058),
        ("lowerarm_l", 0.058, 0.045),
        ("upperarm_r", 0.066, 0.058),
        ("lowerarm_r", 0.058, 0.045),
    )
    for bone_name, radius_start, radius_end in sleeve_specs:
        bone = armature.data.bones.get(bone_name)
        require(bone is not None, f"Game-engine rig is missing {bone_name}")
        a = Vector(bone.head_local)
        b = Vector(bone.tail_local)
        axis = b - a
        require(axis.length > 0.001, f"Invalid arm bone length: {bone_name}")
        axis.normalize()

        reference = Vector((0.0, 0.0, 1.0))
        if abs(axis.dot(reference)) > 0.92:
            reference = Vector((0.0, 1.0, 0.0))
        u = axis.cross(reference).normalized()
        v = axis.cross(u).normalized()

        start_v = len(vertices)
        steps, sides = 10, 20
        for step in range(steps + 1):
            t = step / steps
            center = a.lerp(b, t)
            radius = radius_start * (1.0 - t) + radius_end * t
            for j in range(sides):
                angle = 2.0 * math.pi * j / sides
                point = center + radius * (math.cos(angle) * u + math.sin(angle) * v)
                vertices.append(tuple(point))
                weights.append({bone_name: 1.0})

        for step in range(steps):
            for j in range(sides):
                nj = (j + 1) % sides
                base = start_v + step * sides
                nxt = start_v + (step + 1) * sides
                faces.append((base + j, base + nj, nxt + nj, nxt + j))

        # Close sleeve ends so no hollow tube openings are visible.
        faces.append(tuple(start_v + j for j in reversed(range(sides))))
        end_start = start_v + steps * sides
        faces.append(tuple(end_start + j for j in range(sides)))

    coat_material = create_material(
        "M_Elian_Coat_ForestWool",
        palette["coat"],
        roughness=0.86,
        metallic=0.0,
        noise_scale=235.0,
        bump_strength=0.12,
    )
    coat = armature_mesh_object(
        "Elian_Coat_Main", vertices, faces, armature, collection, coat_material
    )
    set_vertex_weights(coat, weights)
    solidify = coat.modifiers.new("Coat_Cloth_Thickness", "SOLIDIFY")
    solidify.thickness = 0.005
    bevel = coat.modifiers.new("Coat_Edge_Softening", "BEVEL")
    bevel.width = 0.0025
    bevel.segments = 2

    # Brown leather front facings sit on -Y, the visible front of the character.
    trim_vertices, trim_faces, trim_weights = [], [], []
    trim_levels = [
        (0.505, 0.020, -0.137), (0.425, 0.023, -0.132),
        (0.285, 0.028, -0.126), (0.145, 0.033, -0.127),
        (0.005, 0.038, -0.139), (-0.145, 0.043, -0.149),
        (-0.265, 0.047, -0.154),
    ]
    for side in (-1.0, 1.0):
        start = len(trim_vertices)
        for z, x_abs, y in trim_levels:
            x = side * x_abs
            trim_vertices.extend([
                (x - side * 0.010, y, pelvis_z + z),
                (x + side * 0.010, y - 0.002, pelvis_z + z),
            ])
            trim_weights.extend([torso_weights(z, x), torso_weights(z, x)])
        for i in range(len(trim_levels) - 1):
            b = start + i * 2
            trim_faces.append((b, b + 1, b + 3, b + 2))

    trim_material = create_material(
        "M_Elian_Coat_LeatherFacing",
        palette["coat_trim"],
        0.70,
        0.0,
        190.0,
        0.09,
    )
    trim = armature_mesh_object(
        "Elian_Coat_FrontFacings",
        trim_vertices,
        trim_faces,
        armature,
        collection,
        trim_material,
    )
    set_vertex_weights(trim, trim_weights)
    trim_solid = trim.modifiers.new("Facing_Thickness", "SOLIDIFY")
    trim_solid.thickness = 0.004
    trim_bevel = trim.modifiers.new("Facing_Edges", "BEVEL")
    trim_bevel.width = 0.002
    trim_bevel.segments = 2

    # Layered lapels make the garment read as a tailored field coat.
    lapel_vertices, lapel_faces, lapel_weights = [], [], []
    for side in (-1.0, 1.0):
        start = len(lapel_vertices)
        panel = [
            (side * 0.040, -0.142, 0.505),
            (side * 0.082, -0.145, 0.475),
            (side * 0.058, -0.153, 0.405),
            (side * 0.016, -0.157, 0.345),
        ]
        for x, y, z in panel:
            lapel_vertices.append((x, y, pelvis_z + z))
            lapel_weights.append(torso_weights(z, x))
        lapel_faces.extend([
            (start, start + 1, start + 2),
            (start, start + 2, start + 3),
        ])

    lapel_material = create_material(
        "M_Elian_Coat_Lapels",
        palette["coat_trim"],
        0.72,
        0.0,
        180.0,
        0.08,
    )
    lapels = armature_mesh_object(
        "Elian_Coat_Lapels",
        lapel_vertices,
        lapel_faces,
        armature,
        collection,
        lapel_material,
    )
    set_vertex_weights(lapels, lapel_weights)
    lapel_solid = lapels.modifiers.new("Lapels_Thickness", "SOLIDIFY")
    lapel_solid.thickness = 0.004
    lapel_bevel = lapels.modifiers.new("Lapels_Edges", "BEVEL")
    lapel_bevel.width = 0.002
    lapel_bevel.segments = 2

    # Functional-looking front pockets and restrained brass closures.
    for side in (-1.0, 1.0):
        make_weighted_box(
            f"Elian_Coat_Pocket_{'L' if side < 0 else 'R'}",
            (side * 0.125, -0.146, pelvis_z - 0.059),
            (0.092, 0.012, 0.078),
            armature,
            collection,
            trim_material,
            "pelvis",
            0.006,
        )
        make_weighted_box(
            f"Elian_Coat_PocketFlap_{'L' if side < 0 else 'R'}",
            (side * 0.125, -0.155, pelvis_z - 0.019),
            (0.096, 0.010, 0.020),
            armature,
            collection,
            lapel_material,
            "pelvis",
            0.004,
        )

    brass = create_material(
        "M_Elian_Coat_BrassButtons", palette["brass"], 0.3, 0.65, 90.0, 0.02
    )
    for index, z in enumerate((0.285, 0.215, 0.145, 0.075)):
        button = make_cylinder_prop(
            f"Elian_Coat_Button_{index + 1}",
            (0.052, -0.158, pelvis_z + z),
            0.009,
            0.004,
            armature,
            collection,
            brass,
            "spine_02",
            20,
        )
        button.rotation_euler[0] = math.radians(90.0)

    return coat
def make_weighted_box(name, center, size, armature, collection, material, group_name="pelvis", bevel_width=0.012):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    link_to_character_collection(obj, collection)
    obj.parent = armature
    obj.location = center
    obj.rotation_euler = (0.0, 0.0, 0.0)
    modifier = obj.modifiers.new("Elian_Armature", "ARMATURE")
    modifier.object = armature
    group = obj.vertex_groups.new(name=group_name)
    group.add(list(range(len(obj.data.vertices))), 1.0, "REPLACE")
    obj.data.materials.append(material)
    bevel = obj.modifiers.new("Soft_Edges", "BEVEL")
    bevel.width = bevel_width
    bevel.segments = 3
    bevel.profile = 0.5
    obj.modifiers.new("Weighted_Normals", "WEIGHTED_NORMAL")
    return obj


def make_cylinder_prop(name, location, radius, depth, armature, collection, material, group_name="pelvis", vertices=32):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=location)
    obj = bpy.context.object
    obj.name = name
    link_to_character_collection(obj, collection)
    obj.parent = armature
    obj.location = location
    modifier = obj.modifiers.new("Elian_Armature", "ARMATURE")
    modifier.object = armature
    group = obj.vertex_groups.new(name=group_name)
    group.add(list(range(len(obj.data.vertices))), 1.0, "REPLACE")
    obj.data.materials.append(material)
    bevel = obj.modifiers.new("Machined_Edges", "BEVEL")
    bevel.width = min(0.004, depth * 0.22)
    bevel.segments = 3
    obj.modifiers.new("Weighted_Normals", "WEIGHTED_NORMAL")
    return obj


def make_field_gear(armature, collection, palette):
    pelvis_bone = armature.data.bones.get("pelvis")
    require(pelvis_bone is not None, "Game-engine rig has no pelvis bone")
    pelvis_z = float(pelvis_bone.head_local.z)

    def at_pelvis_height(x, y, armature_space_z):
        return (x, y, pelvis_z + armature_space_z)

    leather = create_material(
        "M_Elian_Leather_Oiled", palette["leather"], 0.72, 0.0, 230.0, 0.16
    )
    leather_trim = create_material(
        "M_Elian_Leather_Trim", palette["coat_trim"], 0.66, 0.0, 180.0, 0.12
    )
    brass = create_material(
        "M_Elian_Brass", palette["brass"], 0.28, 0.72, 85.0, 0.025
    )
    paper = create_material(
        "M_Elian_FieldPaper", palette["paper"], 0.84, 0.0, 320.0, 0.035
    )

    # Compact satchel sits beside the pelvis instead of near the feet.
    bag = make_weighted_box(
        "Elian_FieldSatchel_Body",
        at_pelvis_height(0.235, 0.135, 0.105),
        (0.185, 0.105, 0.235),
        armature, collection, leather, "pelvis", 0.018
    )
    flap = make_weighted_box(
        "Elian_FieldSatchel_Flap",
        at_pelvis_height(0.235, 0.078, 0.182),
        (0.175, 0.026, 0.073),
        armature, collection, leather_trim, "pelvis", 0.010
    )
    buckle = make_weighted_box(
        "Elian_Satchel_Buckle",
        at_pelvis_height(0.235, 0.061, 0.182),
        (0.036, 0.012, 0.028),
        armature, collection, brass, "pelvis", 0.004
    )

    # The field journal is secured to the satchel's outer side at hip height.
    journal = make_weighted_box(
        "Elian_FieldJournal_Cover",
        at_pelvis_height(0.336, 0.117, 0.105),
        (0.085, 0.026, 0.118),
        armature, collection, leather_trim, "pelvis", 0.007
    )
    pages = make_weighted_box(
        "Elian_FieldJournal_Pages",
        at_pelvis_height(0.336, 0.099, 0.105),
        (0.075, 0.010, 0.108),
        armature, collection, paper, "pelvis", 0.004
    )
    spine = make_weighted_box(
        "Elian_FieldJournal_Spine",
        at_pelvis_height(0.293, 0.099, 0.105),
        (0.010, 0.013, 0.118),
        armature, collection, leather, "pelvis", 0.003
    )

    # Brass compass faces outward from the front shoulder strap.
    compass_location = at_pelvis_height(0.165, -0.153, 0.315)
    compass = make_cylinder_prop(
        "Elian_Compass_Bezel",
        compass_location, 0.034, 0.012,
        armature, collection, brass, "spine_02"
    )
    compass.rotation_euler[0] = math.radians(90.0)
    face_location = at_pelvis_height(0.165, -0.161, 0.315)
    face = make_cylinder_prop(
        "Elian_Compass_Dial",
        face_location, 0.027, 0.006,
        armature, collection, paper, "spine_02"
    )
    face.rotation_euler[0] = math.radians(90.0)
    needle_mat = create_material(
        "M_Elian_CompassNeedle",
        (0.30, 0.13, 0.055, 1.0),
        0.4,
        0.25,
        100.0,
        0.01,
    )
    needle = make_weighted_box(
        "Elian_Compass_Needle",
        at_pelvis_height(0.165, -0.166, 0.315),
        (0.004, 0.003, 0.040),
        armature, collection, needle_mat, "spine_02", 0.001
    )
    needle.rotation_euler[1] = math.radians(24.0)

    strap_vertices, strap_faces, strap_weights = [], [], []
    strap_path = [
        (-0.15, 0.145, 0.54),
        (-0.08, 0.157, 0.42),
        (0.02, 0.160, 0.30),
        (0.13, 0.154, 0.18),
        (0.23, 0.145, 0.09),
    ]
    width = 0.025
    for x, y, relative_z in strap_path:
        z = relative_z
        strap_vertices.extend([
            (x - width / 2, y, pelvis_z + z),
            (x + width / 2, y, pelvis_z + z),
        ])
        strap_weights.extend([
            torso_weights(relative_z, x),
            torso_weights(relative_z, x),
        ])
    for i in range(len(strap_path) - 1):
        b = i * 2
        strap_faces.append((b, b + 1, b + 3, b + 2))

    strap_mat = create_material(
        "M_Elian_SatchelStrap", palette["leather"], 0.74, 0.0, 210.0, 0.13
    )
    strap = armature_mesh_object(
        "Elian_Satchel_BackStrap",
        strap_vertices,
        strap_faces,
        armature,
        collection,
        strap_mat,
    )
    set_vertex_weights(strap, strap_weights)
    solid = strap.modifiers.new("Strap_Thickness", "SOLIDIFY")
    solid.thickness = 0.006
    bevel = strap.modifiers.new("Strap_Edges", "BEVEL")
    bevel.width = 0.003
    bevel.segments = 2

    return [bag, flap, buckle, journal, pages, spine, compass, face, needle, strap]


def add_wind_hair_chain(armature, hair_object) -> dict:
    """Add a weighted three-bone ponytail chain for Unreal Spring Controller dynamics."""
    require(hair_object is not None and hair_object.type == "MESH", "Ponytail hair mesh was not imported")
    head_bone = armature.data.bones.get("head")
    require(head_bone is not None, "Game-engine rig has no head bone")

    head_tail = Vector(head_bone.tail_local)
    chain_root = head_tail + Vector((0.0, 0.045, -0.035))
    offsets = (
        Vector((0.0, 0.075, -0.040)),
        Vector((0.0, 0.065, -0.075)),
        Vector((0.0, 0.045, -0.085)),
    )
    chain_points = [chain_root]
    for offset in offsets:
        chain_points.append(chain_points[-1] + offset)

    bpy.context.view_layer.objects.active = armature
    if armature.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    armature.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")

    edit_bones = armature.data.edit_bones
    parent = edit_bones.get("head")
    previous = parent
    for index in range(3):
        bone_name = f"hair_{index + 1:02d}"
        existing = edit_bones.get(bone_name)
        if existing is not None:
            edit_bones.remove(existing)
        bone = edit_bones.new(bone_name)
        bone.head = chain_points[index]
        bone.tail = chain_points[index + 1]
        bone.parent = previous
        bone.use_connect = False
        bone.use_deform = True
        previous = bone

    bpy.ops.object.mode_set(mode="OBJECT")

    armature_inverse = armature.matrix_world.inverted_safe()
    hair_to_armature = armature_inverse @ hair_object.matrix_world
    cumulative = [0.0]
    for index in range(3):
        cumulative.append(cumulative[-1] + (chain_points[index + 1] - chain_points[index]).length)
    total_length = max(cumulative[-1], 0.0001)

    selected_weights = []
    for vertex in hair_object.data.vertices:
        point = hair_to_armature @ vertex.co
        best_distance = 1.0e9
        best_progress = 0.0
        for segment in range(3):
            start = chain_points[segment]
            end = chain_points[segment + 1]
            axis = end - start
            length_squared = max(axis.length_squared, 0.0001)
            alpha = max(0.0, min(1.0, (point - start).dot(axis) / length_squared))
            closest = start + axis * alpha
            distance = (point - closest).length
            if distance < best_distance:
                best_distance = distance
                best_progress = (cumulative[segment] + alpha * axis.length) / total_length

        if best_distance <= 0.19 and best_progress >= 0.015:
            t = max(0.0, min(1.0, best_progress))
            w0 = max(0.0, 1.0 - t * 2.0)
            w1 = max(0.0, 1.0 - abs(t - 0.5) * 2.0)
            w2 = max(0.0, (t - 0.5) * 2.0)
            total = max(w0 + w1 + w2, 0.0001)
            selected_weights.append((vertex.index, (w0 / total, w1 / total, w2 / total)))

    if selected_weights:
        indices = [entry[0] for entry in selected_weights]
        for group in list(hair_object.vertex_groups):
            try:
                group.remove(indices)
            except RuntimeError:
                pass

        groups = [
            hair_object.vertex_groups.get(f"hair_{index:02d}")
            or hair_object.vertex_groups.new(name=f"hair_{index:02d}")
            for index in range(1, 4)
        ]
        for vertex_index, weights in selected_weights:
            for group, weight in zip(groups, weights):
                if weight > 0.001:
                    group.add([vertex_index], float(weight), "REPLACE")

    hair_object["QuietAtlas_HairSecondaryWeightedVertices"] = len(selected_weights)
    log(f"Added ponytail spring chain; weighted vertices={len(selected_weights)}")
    return {
        "bone_names": ["hair_01", "hair_02", "hair_03"],
        "weighted_vertex_count": len(selected_weights),
        "chain_length_m": round(total_length, 4),
    }


def create_studio():
    studio = bpy.data.collections.new("ELIAN_PREVIEW_STUDIO")
    bpy.context.scene.collection.children.link(studio)
    ground_mat = create_material("M_Studio_Ground", (0.055, 0.064, 0.060, 1.0), 0.92, 0.0, 38.0, 0.02)
    bpy.ops.mesh.primitive_plane_add(size=200.0, location=(0.0, 0.0, 0.0))
    ground = bpy.context.object
    ground.name = "Preview_Ground"
    link_to_character_collection(ground, studio)
    ground.data.materials.append(ground_mat)

    camera_data = bpy.data.cameras.new("Elian_Preview_Camera")
    camera = bpy.data.objects.new("Elian_Preview_Camera", camera_data)
    studio.objects.link(camera)
    camera.location = (2.15, -4.25, 1.55)
    target = Vector((0.0, 0.0, 0.82))
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera_data.lens = 58.0
    camera_data.dof.use_dof = False
    bpy.context.scene.camera = camera

    def area_light(name, location, energy, size, color):
        data = bpy.data.lights.new(name, type="AREA")
        data.energy = energy
        data.shape = "DISK"
        data.size = size
        data.color = color
        obj = bpy.data.objects.new(name, data)
        studio.objects.link(obj)
        obj.location = location
        obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()
        return obj

    area_light("Key_Softbox", (2.7, -3.4, 3.2), 520.0, 3.2, (1.0, 0.88, 0.75))
    area_light("Fill_Softbox", (-3.0, -2.0, 1.4), 260.0, 3.0, (0.72, 0.82, 1.0))
    area_light("Rim_Softbox", (0.3, 2.4, 2.7), 620.0, 2.2, (0.77, 0.92, 0.84))
    return studio


def validate_character(
    basemesh,
    armature,
    generated_objects: list[bpy.types.Object],
    hair_secondary_data: dict,
) -> dict:
    require(armature is not None and armature.type == "ARMATURE", "MPFB did not create an armature")
    require(basemesh is not None and basemesh.type == "MESH", "MPFB did not create a body mesh")
    require(isinstance(hair_secondary_data, dict), "Ponytail secondary-motion rig data is missing")
    hair_bones = {"hair_01", "hair_02", "hair_03"}
    require(
        set(hair_secondary_data.get("bone_names", [])) == hair_bones,
        "Ponytail secondary-motion rig must contain hair_01, hair_02, and hair_03",
    )
    require(
        int(hair_secondary_data.get("weighted_vertex_count", 0)) > 0,
        "Ponytail secondary-motion chain has no weighted hair vertices",
    )

    bone_names = {bone.name for bone in armature.data.bones}
    expected_bones = {
        "pelvis", "spine_01", "spine_02", "spine_03", "head",
        "upperarm_l", "upperarm_r", "hand_l", "hand_r",
        "thigh_l", "thigh_r", *hair_bones,
    }
    missing = sorted(expected_bones - bone_names)
    require(not missing, "Game-engine rig is missing required bones: " + ", ".join(missing))
    mesh_objects = [obj for obj in generated_objects if obj and obj.type == "MESH"]
    require(len(mesh_objects) >= 8, f"Expected a composed character with at least 8 mesh objects; found {len(mesh_objects)}")
    required_names = ["Elian_Coat_Main", "Elian_FieldSatchel_Body", "Elian_FieldJournal_Cover", "Elian_Compass_Bezel"]
    missing_objects = [name for name in required_names if name not in bpy.data.objects]
    require(not missing_objects, "Missing custom equipment objects: " + ", ".join(missing_objects))
    for obj in mesh_objects:
        if obj.name.startswith("Elian_"):
            require(len(obj.data.vertices) > 0, f"Empty custom mesh: {obj.name}")
    shape_key_blocks = (
        list(basemesh.data.shape_keys.key_blocks)
        if basemesh.data.shape_keys is not None
        else []
    )
    face_shape_key_count = max(0, len(shape_key_blocks) - 1)
    return {
        "mesh_object_count": len(mesh_objects),
        "armature_bone_count": len(bone_names),
        "face_shape_key_count": face_shape_key_count,
        "required_bones": sorted(expected_bones),
        "custom_meshes": [obj.name for obj in mesh_objects if obj.name.startswith("Elian_")],
        "hair_secondary_chain": hair_secondary_data,
    }


def save_and_export(armature, character_collection, output_dir: Path):
    output_dir.mkdir(parents=True, exist_ok=True)
    blend_path = output_dir / "ElianRaven_Character.blend"
    fbx_path = output_dir / "ElianRaven_Character.fbx"
    preview_path = output_dir / "ElianRaven_Preview.png"
    preview_front = output_dir / "ElianRaven_Preview_Front.png"
    preview_back = output_dir / "ElianRaven_Preview_Back.png"

    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE_NEXT"
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 1800
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "AgX"
    scene.render.image_settings.color_depth = "8"
    if scene.world:
        scene.world.color = (0.035, 0.045, 0.04)

    camera = bpy.data.objects.get("Elian_Preview_Camera")
    require(camera is not None and camera.type == "CAMERA", "Preview camera is missing")
    camera_data = camera.data
    camera_data.lens = 52.0

    # Keep one canonical three-quarter image for clients and produce extra
    # orthogonal views so clothing placement can be checked before approval.
    target = Vector((0.0, 0.0, 0.88))
    views = [
        ("front", Vector((0.0, -4.65, 1.12)), preview_front),
        ("three_quarter", Vector((2.15, -4.25, 1.52)), preview_path),
        ("back", Vector((0.0, 4.65, 1.12)), preview_back),
    ]

    bpy.ops.wm.save_as_mainfile(filepath=str(blend_path))
    log(f"Saved Blender source: {blend_path}")

    try:
        for view_name, location, output_path in views:
            camera.location = location
            camera.rotation_euler = (target - location).to_track_quat("-Z", "Y").to_euler()
            scene.render.filepath = str(output_path)
            log(f"Rendering character preview: {view_name}")
            bpy.ops.render.render(write_still=True)
    except Exception as render_error:
        log(f"EEVEE preview failed; falling back to Workbench: {render_error}")
        scene.render.engine = "BLENDER_WORKBENCH"
        scene.display.shading.light = "STUDIO"
        scene.display.shading.color_type = "MATERIAL"
        scene.display.shading.show_shadows = True
        scene.display.shading.show_cavity = True
        for view_name, location, output_path in views:
            camera.location = location
            camera.rotation_euler = (target - location).to_track_quat("-Z", "Y").to_euler()
            scene.render.filepath = str(output_path)
            log(f"Rendering Workbench preview: {view_name}")
            bpy.ops.render.render(write_still=True)

    for output_path in (preview_path, preview_front, preview_back):
        require(
            output_path.is_file() and output_path.stat().st_size > 1024,
            f"Preview render was not created: {output_path.name}",
        )
        log(f"Rendered preview: {output_path}")

    bpy.ops.object.select_all(action="DESELECT")
    export_objects = []
    for obj in character_collection.objects:
        if obj.type in {"MESH", "ARMATURE"}:
            obj.select_set(True)
            export_objects.append(obj)
    require(armature in export_objects, "Armature is not included in the FBX export selection")
    bpy.context.view_layer.objects.active = armature
    bpy.ops.export_scene.fbx(
        filepath=str(fbx_path),
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="-Z",
        axis_up="Y",
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        use_tspace=True,
        add_leaf_bones=False,
        bake_anim=False,
        path_mode="COPY",
        embed_textures=True,
    )
    require(fbx_path.is_file() and fbx_path.stat().st_size > 1024, "FBX export was not created")
    log(f"Exported FBX: {fbx_path}")
    return blend_path, fbx_path, preview_path

def main():
    started = time.time()
    require(tuple(bpy.app.version) >= BLENDER_MIN, f"Blender {BLENDER_MIN}+ required; found {bpy.app.version_string}")
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    enable_mpfb()
    services = get_services()
    install_asset_packs(services)
    face_units_installed = install_face_units(services)
    HumanService = services["HumanService"]
    TargetService = services["TargetService"]
    AssetService = services["AssetService"]
    FaceService = services["FaceService"]

    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for collection in list(bpy.data.collections):
        if collection.name.startswith("ELIAN_"):
            bpy.data.collections.remove(collection)
    character_collection = bpy.data.collections.new("ELIAN_RAVEN_CHARACTER")
    bpy.context.scene.collection.children.link(character_collection)

    macro = TargetService.get_default_macro_info_dict()
    macro.update({
        "gender": 0.0, "age": 0.34, "muscle": 0.50,
        "weight": 0.50, "proportions": 0.50, "height": 0.52,
        "cupsize": 0.50, "firmness": 0.50,
    })
    basemesh = HumanService.create_human(
        mask_helpers=True,
        detailed_helpers=True,
        extra_vertex_groups=True,
        feet_on_ground=True,
        scale=0.1,
        macro_detail_dict=macro,
    )
    basemesh.name = "Elian_Raven_Body"
    link_to_character_collection(basemesh, character_collection)

    skin_path = AssetService.find_asset_absolute_path(
        "callharvey3d_midtoned_female.mhmat",
        asset_subdir="skins",
    )
    require(
        skin_path is not None and os.path.isfile(skin_path),
        "Required CC0 skin material not found: skins/callharvey3d_midtoned_female.mhmat",
    )
    HumanService.set_character_skin(
        skin_path,
        basemesh,
        skin_type="GAMEENGINE",
        material_instances=False,
    )
    for polygon in basemesh.data.polygons:
        polygon.use_smooth = True

    armature = HumanService.add_builtin_rig(basemesh, "game_engine", import_weights=True)
    require(armature is not None, "MPFB could not create the game_engine rig")
    armature.name = "Elian_Raven_Rig"
    armature.data.name = "Elian_Raven_Skeleton"
    link_to_character_collection(armature, character_collection)

    face_assets = [
        ("eyes", "high-poly/high-poly.mhclo", "Eyes", CHARACTER["palette"]["hair"]),
        ("eyebrows", "eyebrow001.mhclo", "Eyebrows", CHARACTER["palette"]["hair"]),
        ("eyelashes", "eyelashes01.mhclo", "Eyelashes", (0.025, 0.018, 0.012, 1.0)),
        ("teeth", "teeth_base.mhclo", "Teeth", (0.82, 0.79, 0.70, 1.0)),
        ("tongue", "tongue01.mhclo", "Tongue", (0.45, 0.12, 0.13, 1.0)),
        ("hair", "ponytail01.mhclo", "Hair", CHARACTER["palette"]["hair"]),
    ]
    clothing_assets = [
        ("clothes", "toigo_fisherman_sweater.mhclo", "Clothes", CHARACTER["palette"]["sweater"]),
        ("clothes", "cortu_cargo_pants.mhclo", "Clothes", CHARACTER["palette"]["trousers"]),
        ("clothes", "toigo_ankle_boots_female.mhclo", "Clothes", CHARACTER["palette"]["leather"]),
    ]
    created_assets = [basemesh, armature]
    hair_object = None
    for subdir, filename, asset_type, tint in face_assets + clothing_assets:
        asset_path = resolve_asset(AssetService, filename, subdir, required=True)

        alternative_materials = None
        if subdir == "eyes":
            # "brown" is an MHMAT material, not an MHCLO geometry asset.
            # The high-poly eye mesh carries a UUID; MPFB uses that UUID to
            # resolve the alternate brown material from eyes/materials.
            brown_eye_material = AssetService.find_asset_absolute_path(
                "materials/brown.mhmat",
                asset_subdir="eyes",
            )
            require(
                brown_eye_material is not None and os.path.isfile(brown_eye_material),
                "Required MPFB eye material not found: eyes/materials/brown.mhmat",
            )
            eyes_uuid = read_mhclo_uuid(asset_path)
            alternative_materials = {eyes_uuid: "materials/brown.mhmat"}

        obj = HumanService.add_mhclo_asset(
            asset_path,
            basemesh,
            asset_type=asset_type,
            material_type="GAMEENGINE",
            alternative_materials=alternative_materials,
            set_up_rigging=True,
            interpolate_weights=True,
            import_subrig=True,
            import_weights=True,
        )
        if obj:
            # Keep natural eye/hair/face materials; use project-owned PBR
            # materials for clothing so the palette is deterministic.
            if subdir == "clothes":
                if "fisherman_sweater" in filename:
                    assign_single_material(
                        obj,
                        "M_Elian_Sweater_MutedOlive",
                        (0.105, 0.145, 0.108, 1.0),
                        0.88,
                        260.0,
                        0.12,
                    )
                elif "cargo_pants" in filename:
                    assign_single_material(
                        obj,
                        "M_Elian_Trousers_CharcoalEarth",
                        (0.075, 0.074, 0.064, 1.0),
                        0.90,
                        210.0,
                        0.10,
                    )
                elif "ankle_boots" in filename:
                    assign_single_material(
                        obj,
                        "M_Elian_Boots_WornLeather",
                        (0.045, 0.018, 0.009, 1.0),
                        0.72,
                        180.0,
                        0.12,
                    )
            elif subdir == "hair":
                assign_single_material(
                    obj,
                    "M_Elian_Hair_NaturalDarkBrown",
                    CHARACTER["palette"]["hair"],
                    0.78,
                    175.0,
                    0.045,
                )
            elif subdir != "eyes":
                tint_object(obj, tint, factor=0.26 if subdir in {"teeth", "tongue"} else 0.42)
            link_to_character_collection(obj, character_collection)
            created_assets.append(obj)
            if subdir == "hair":
                hair_object = obj

    face_shape_key_count = 0
    if face_units_installed:
        try:
            FaceService.load_targets(
                basemesh,
                load_microsoft_visemes=False,
                load_meta_visemes=False,
                load_arkit_faceunits=True,
            )
            FaceService.interpolate_targets(basemesh)
            face_shape_key_count = max(
                0,
                len(basemesh.data.shape_keys.key_blocks) - 1
                if basemesh.data.shape_keys is not None else 0,
            )
            log(f"Loaded {face_shape_key_count} facial blendshape targets on Elian")
        except Exception as exc:
            log(f"Optional facial blendshape generation failed; continuing without it: {exc}")

    hair_secondary_data = add_wind_hair_chain(armature, hair_object)

    coat = make_coat(armature, character_collection, CHARACTER["palette"])
    created_assets.append(coat)
    created_assets.extend(make_field_gear(armature, character_collection, CHARACTER["palette"]))
    for obj in list(character_collection.objects):
        if obj.type == "MESH" and obj.parent is None and obj != basemesh:
            obj.parent = armature

    create_studio()
    validation = validate_character(basemesh, armature, created_assets, hair_secondary_data)
    blend_path, fbx_path, preview_path = save_and_export(armature, character_collection, OUTPUT_DIR)
    manifest = {
        "character": CHARACTER,
        "build": {
            "blender_version": bpy.app.version_string,
            "engine": "Blender Eevee Next preview; FBX for Unreal Engine import",
            "rig": "MPFB game_engine",
            "mpfb_version": "2.0.18 expected; verify add-on manifest in build environment",
            "validation": validation,
            "face_units_installed": face_units_installed,
            "face_shape_key_count": face_shape_key_count,
            "hair_secondary_chain": hair_secondary_data,
            "elapsed_seconds": round(time.time() - started, 2),
            "files": {"blend": str(blend_path), "fbx": str(fbx_path), "preview": str(preview_path)},
            "license_notes": {
                "MPFB_source": "GNU GPL-3.0-or-later; tool code, not bundled with game character",
                "system_assets": "CC0; eyes, eyebrows, eyelashes, teeth, tongue and hair",
                "shirts01": "CC0",
                "pants01": "CC0",
                "shoes01": "CC0",
                "custom_coat_and_field_gear": "Original project-generated geometry",
            },
        },
    }
    manifest_path = OUTPUT_DIR / "ElianRaven_BuildManifest.json"
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8")
    log(f"Wrote manifest: {manifest_path}")
    log("ELIAN CHARACTER BUILD COMPLETED")


if __name__ == "__main__":
    main()
