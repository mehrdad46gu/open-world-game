"""
Builds a small graybox test level for The Quiet Atlas.
Run inside Unreal Editor after compiling the QuietAtlas C++ module:
Tools > Execute Python Script > select this file.

The script intentionally creates a prototype map only. It can be re-run to
rebuild that map; save any other open work before running it.
"""
import random
import unreal

MAP_PATH = "/Game/Maps/Mehdasht/Mehdasht_Prototype"
MATERIAL_FOLDER = "/Game/World/Materials"


def require_asset(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not asset:
        raise RuntimeError("Required Unreal asset was not found: " + path)
    return asset


def make_solid_material(asset_tools, name, color, roughness=0.85):
    asset_path = MATERIAL_FOLDER + "/" + name + "." + name
    material = unreal.EditorAssetLibrary.load_asset(asset_path)
    if material:
        return material

    material = asset_tools.create_asset(
        name,
        MATERIAL_FOLDER,
        unreal.Material,
        unreal.MaterialFactoryNew()
    )
    if not material:
        raise RuntimeError("Could not create material: " + name)

    color_node = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionConstant3Vector,
        -350,
        0
    )
    color_node.set_editor_property(
        "constant",
        unreal.LinearColor(color[0], color[1], color[2], 1.0)
    )
    if not unreal.MaterialEditingLibrary.connect_material_property(
        color_node, "", unreal.MaterialProperty.MP_BASE_COLOR
    ):
        raise RuntimeError("Could not connect base color for " + name)

    roughness_node = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionConstant,
        -350,
        180
    )
    roughness_node.set_editor_property("r", roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        roughness_node, "", unreal.MaterialProperty.MP_ROUGHNESS
    )
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(material.get_path_name(), False)
    return material


def make_physical_material(asset_tools, name, surface_enum_name, friction, static_friction):
    folder = "/Game/World/Physics"
    unreal.EditorAssetLibrary.make_directory(folder)
    asset_path = folder + "/" + name + "." + name
    physical_material = unreal.EditorAssetLibrary.load_asset(asset_path)
    if not physical_material:
        physical_material = asset_tools.create_asset(
            name,
            folder,
            unreal.PhysicalMaterial,
            unreal.PhysicalMaterialFactoryNew()
        )
    if not physical_material:
        raise RuntimeError("Could not create physical material: " + name)

    surface_enum = getattr(unreal.PhysicalSurface, surface_enum_name, None)
    if surface_enum is None:
        raise RuntimeError("Unreal PhysicalSurface enum is missing: " + surface_enum_name)

    physical_material.set_editor_property("surface_type", surface_enum)
    physical_material.set_editor_property("friction", friction)
    physical_material.set_editor_property("static_friction", static_friction)
    physical_material.set_editor_property("restitution", 0.0)
    unreal.EditorAssetLibrary.save_asset(physical_material.get_path_name(), False)
    return physical_material


def create_ground_physical_materials(asset_tools):
    return {
        "deep_mud": make_physical_material(
            asset_tools, "PM_DeepMud", "SURFACE_TYPE1", 0.95, 1.0
        ),
        "wet_soil": make_physical_material(
            asset_tools, "PM_WetSoil", "SURFACE_TYPE2", 0.82, 0.9
        ),
        "dry_soil": make_physical_material(
            asset_tools, "PM_DrySoil", "SURFACE_TYPE3", 0.72, 0.8
        ),
        "sand": make_physical_material(
            asset_tools, "PM_Sand", "SURFACE_TYPE4", 0.8, 0.86
        ),
        "loose_gravel": make_physical_material(
            asset_tools, "PM_LooseGravel", "SURFACE_TYPE5", 0.68, 0.74
        ),
    }


def spawn_mesh(
    actor_system, mesh, location, scale, material, label,
    rotation=None, collision=True, phys_material=None
):
    if rotation is None:
        rotation = unreal.Rotator(0.0, 0.0, 0.0)

    actor = actor_system.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(location[0], location[1], location[2]),
        rotation
    )
    if not actor:
        raise RuntimeError("Could not spawn mesh actor: " + label)

    component = actor.static_mesh_component
    component.set_static_mesh(mesh)
    component.set_material(0, material)
    if not collision:
        component.set_collision_profile_name("NoCollision")
    if phys_material:
        component.set_phys_material_override(phys_material)
    actor.set_actor_scale3d(unreal.Vector(scale[0], scale[1], scale[2]))
    actor.set_actor_label(label)
    return actor


def spawn_environment_lighting(actor_system):
    sun = actor_system.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 0.0, 5000.0),
        unreal.Rotator(-38.0, -28.0, 0.0)
    )
    if sun:
        sun.set_actor_label("Avera - Sun")
        sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent)
        if sun_component:
            sun_component.set_atmosphere_sun_light(True)

    sky = actor_system.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(0.0, 0.0, 1000.0),
        unreal.Rotator(0.0, 0.0, 0.0)
    )
    if sky:
        sky.set_actor_label("Avera - Skylight")
        component = sky.get_component_by_class(unreal.SkyLightComponent)
        if component:
            component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)

    atmosphere = actor_system.spawn_actor_from_class(
        unreal.SkyAtmosphere,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0)
    )
    if atmosphere:
        atmosphere.set_actor_label("Avera - Sky Atmosphere")

    fog = actor_system.spawn_actor_from_class(
        unreal.ExponentialHeightFog,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0)
    )
    if fog:
        fog.set_actor_label("Mehdasht - Valley Haze")
        fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        if fog_component:
            fog_component.set_editor_property("fog_density", 0.006)
            fog_component.set_editor_property("fog_height_falloff", 0.22)

    # Capture the generated sky once after the scene geometry and atmosphere exist.
    if sky:
        sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
        if sky_component:
            sky_component.recapture_sky()


def build_level():
    if unreal.EditorAssetLibrary.make_directory("/Game/Maps/Mehdasht") is False:
        unreal.log_warning("Map folder already exists or could not be created.")
    unreal.EditorAssetLibrary.make_directory(MATERIAL_FOLDER)
    unreal.EditorAssetLibrary.make_directory("/Game/World")

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_system = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not level_editor or not actor_system:
        raise RuntimeError("Unreal Editor level/actor subsystems are unavailable.")

    if not level_editor.new_level(MAP_PATH, False):
        raise RuntimeError("Could not create the Mehdasht prototype level.")

    cube = require_asset("/Engine/BasicShapes/Cube.Cube")
    sphere = require_asset("/Engine/BasicShapes/Sphere.Sphere")
    cylinder = require_asset("/Engine/BasicShapes/Cylinder.Cylinder")

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    ground_physics = create_ground_physical_materials(asset_tools)

    grass = make_solid_material(asset_tools, "M_Avera_Grass", (0.055, 0.105, 0.065))
    water = make_solid_material(asset_tools, "M_Avera_River", (0.018, 0.105, 0.155), 0.22)
    wood = make_solid_material(asset_tools, "M_Avera_Wood", (0.19, 0.105, 0.052))
    foliage = make_solid_material(asset_tools, "M_Avera_Foliage", (0.035, 0.105, 0.052))
    stone = make_solid_material(asset_tools, "M_Avera_Stone", (0.18, 0.19, 0.18))
    roof = make_solid_material(asset_tools, "M_Avera_Roof", (0.075, 0.085, 0.09))

    # Ground slab and a narrow river running through the valley.
    spawn_mesh(
        actor_system, cube, (0.0, 0.0, -30.0), (80.0, 80.0, 0.5),
        grass, "Mehdasht - Ground", phys_material=ground_physics["dry_soil"]
    )

    mud_visual = make_solid_material(
        asset_tools, "M_Mehdasht_DeepMud", (0.055, 0.038, 0.023), 0.96
    )
    wet_soil_visual = make_solid_material(
        asset_tools, "M_Mehdasht_WetSoil", (0.12, 0.095, 0.061), 0.9
    )
    sand_visual = make_solid_material(
        asset_tools, "M_Mehdasht_Sand", (0.36, 0.29, 0.17), 0.88
    )
    gravel_visual = make_solid_material(
        asset_tools, "M_Mehdasht_Gravel", (0.20, 0.19, 0.17), 0.92
    )

    # A small terrain-response course away from the cabin and river crossing.
    # Each patch has a real Physical Material so the character's foot trace
    # receives the correct surface type when the player walks over it.
    terrain_course = (
        (-2400.0, -1600.0, mud_visual, ground_physics["deep_mud"], "Deep Mud"),
        (-1400.0, -1600.0, wet_soil_visual, ground_physics["wet_soil"], "Wet Soil"),
        (1400.0, -1600.0, sand_visual, ground_physics["sand"], "Sand"),
        (2400.0, -1600.0, gravel_visual, ground_physics["loose_gravel"], "Loose Gravel"),
    )
    for x, y, patch_material, patch_physics, patch_label in terrain_course:
        spawn_mesh(
            actor_system,
            cube,
            (x, y, 0.0),
            (9.0, 8.0, 0.12),
            patch_material,
            "Ground Test - " + patch_label,
            phys_material=patch_physics
        )

    spawn_mesh(
        actor_system, cube, (0.0, 0.0, -3.5), (4.4, 65.0, 0.025),
        water, "Mehdasht - River", collision=False
    )

    # A simple wooden footbridge across the river.
    for index in range(11):
        x = -700.0 + index * 140.0
        spawn_mesh(
            actor_system, cube, (x, 420.0, 1.0), (0.68, 1.75, 0.12),
            wood, "Bridge - Deck Plank %02d" % (index + 1)
        )
    for side in (-1.0, 1.0):
        spawn_mesh(
            actor_system, cube, (0.0, 420.0 + side * 155.0, 50.0),
            (15.4, 0.12, 0.12), wood, "Bridge - Side Rail"
        )
        for x in (-650.0, 0.0, 650.0):
            spawn_mesh(
                actor_system, cube, (x, 420.0 + side * 155.0, 25.0),
                (0.12, 0.12, 0.75), wood, "Bridge - Rail Post"
            )

    # Rocky valley edges, deliberately placed outside the main play route.
    for side in (-1.0, 1.0):
        for index, y in enumerate((-3000.0, -2200.0, -900.0, 1100.0, 2300.0, 3300.0)):
            x = side * (3200.0 + (index % 2) * 250.0)
            spawn_mesh(
                actor_system, sphere, (x, y, 520.0),
                (17.0, 15.0, 11.0), stone, "Valley Rock %s %02d" % (int(side), index)
            )

    # A small forest with deterministic placement so regeneration is repeatable.
    rng = random.Random(2409)
    tree_index = 0
    for side in (-1.0, 1.0):
        for index in range(15):
            x = side * rng.uniform(1450.0, 2850.0)
            y = rng.uniform(-3000.0, 3000.0)
            if abs(y - 420.0) < 500.0 and abs(x) < 1900.0:
                x = side * 2300.0
            if abs(x - 1450.0) < 600.0 and abs(y - 1450.0) < 600.0:
                continue
            tree_index += 1
            spawn_mesh(
                actor_system, cylinder, (x, y, 130.0),
                (0.48, 0.48, 2.7), wood, "Forest - Trunk %02d" % tree_index
            )
            spawn_mesh(
                actor_system, sphere, (x, y, 300.0),
                (2.8, 2.8, 3.4), foliage, "Forest - Canopy %02d" % tree_index,
                collision=False
            )
            spawn_mesh(
                actor_system, sphere, (x + 80.0, y + 35.0, 420.0),
                (1.9, 1.9, 2.0), foliage, "Forest - Upper Canopy %02d" % tree_index,
                collision=False
            )

    # A small cabin blockout for the first settlement.
    cabin_x, cabin_y = 1450.0, 1450.0
    spawn_mesh(actor_system, cube, (cabin_x, cabin_y, -20.0), (5.0, 4.0, 0.18), wood, "Cabin - Floor")
    spawn_mesh(actor_system, cube, (cabin_x - 240.0, cabin_y, 62.5), (0.2, 4.0, 1.25), wood, "Cabin - West Wall")
    spawn_mesh(actor_system, cube, (cabin_x + 240.0, cabin_y, 62.5), (0.2, 4.0, 1.25), wood, "Cabin - East Wall")
    spawn_mesh(actor_system, cube, (cabin_x, cabin_y - 185.0, 62.5), (5.0, 0.2, 1.25), wood, "Cabin - Back Wall")
    spawn_mesh(actor_system, cube, (cabin_x - 155.0, cabin_y + 185.0, 62.5), (1.9, 0.2, 1.25), wood, "Cabin - Front Left")
    spawn_mesh(actor_system, cube, (cabin_x + 155.0, cabin_y + 185.0, 62.5), (1.9, 0.2, 1.25), wood, "Cabin - Front Right")
    spawn_mesh(actor_system, cube, (cabin_x, cabin_y, 135.0), (5.6, 4.5, 0.16), roof, "Cabin - Roof")
    spawn_mesh(actor_system, cube, (cabin_x, cabin_y + 230.0, 2.0), (1.3, 0.9, 0.14), wood, "Cabin - Porch")

    # A clear player start and a real physics-enabled interactable test object.
    player_start = actor_system.spawn_actor_from_class(
        unreal.PlayerStart,
        unreal.Vector(-1350.0, 420.0, 100.0),
        unreal.Rotator(0.0, 0.0, 0.0)
    )
    if not player_start:
        raise RuntimeError("Could not place the player start.")
    player_start.set_actor_label("Player Start - River Approach")

    interactable_class = getattr(unreal, "QuietAtlasInteractableActor", None)
    if interactable_class is None:
        raise RuntimeError(
            "QuietAtlasInteractableActor is not available. Compile the C++ module and restart the Editor first."
        )

    pickup = actor_system.spawn_actor_from_class(
        interactable_class,
        unreal.Vector(-850.0, 420.0, 31.0),
        unreal.Rotator(0.0, 0.0, 0.0)
    )
    if not pickup:
        raise RuntimeError("Could not create the physics interaction test object.")

    pickup.set_actor_label("Gameplay Test - Carryable Crate")
    pickup.set_actor_scale3d(unreal.Vector(0.72, 0.72, 0.72))
    pickup.set_editor_property("interaction_name", unreal.Text("Wooden crate"))
    pickup.set_editor_property("can_be_physically_held", True)

    pickup_mesh = pickup.get_editor_property("interaction_mesh")
    pickup_mesh.set_static_mesh(cube)
    pickup_mesh.set_material(0, wood)
    pickup_mesh.set_simulate_physics(True)

    discovery_class = getattr(unreal, "QuietAtlasDiscoveryActor", None)
    if discovery_class is None:
        raise RuntimeError("QuietAtlasDiscoveryActor is unavailable; compile the C++ module and restart Editor.")
    discovery = actor_system.spawn_actor_from_class(
        discovery_class,
        unreal.Vector(-360.0, 850.0, 57.5),
        unreal.Rotator(0.0, 180.0, 0.0)
    )
    if not discovery:
        raise RuntimeError("Could not create the journal discovery object.")
    discovery.set_actor_label("Discovery - Old River Marker")
    discovery.set_editor_property("discovery_id", unreal.Name("mehdasht_old_river_marker"))
    discovery.set_editor_property("discovery_title", unreal.Text("The old river crossing"))
    discovery.set_editor_property(
        "discovery_description",
        unreal.Text("The worn marker describes a crossing used before the settlement grew around the valley. Its position suggests that the river once followed a different route.")
    )
    discovery_mesh = discovery.get_editor_property("interaction_mesh")
    discovery_mesh.set_static_mesh(cylinder)
    discovery_mesh.set_material(0, stone)
    discovery_mesh.set_world_scale3d(unreal.Vector(0.35, 0.35, 1.25))

    spawn_environment_lighting(actor_system)

    if not level_editor.save_current_level():
        raise RuntimeError("The prototype level could not be saved.")

    unreal.log("The Quiet Atlas: Mehdasht prototype level was created and saved.")
    unreal.log("Press Play to test movement, E to pick up/release the crate, F5 to save, and F9 to load.")


build_level()
