"""Update the existing HW2 arena, its World Partition actors and the enemy tree."""
import unreal as ue

actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}


def component(label, cls):
    actor = by_label[label]
    actor.modify()
    comp = actor.get_component_by_class(cls)
    comp.modify()
    return comp


moon = component("DirectionalLight", ue.DirectionalLightComponent)
moon.set_intensity(0.65)
moon.set_light_color(ue.LinearColor(0.44, 0.57, 0.95, 1))
by_label["DirectionalLight"].set_actor_rotation(ue.Rotator(pitch=-23, yaw=127, roll=0), False)
sky = component("SkyLight", ue.SkyLightComponent)
sky.set_editor_property("real_time_capture", False)
sky.set_editor_property("source_type", ue.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.set_editor_property("cubemap", ue.EditorAssetLibrary.load_asset("/Engine/MapTemplates/Sky/SunsetAmbientCubemap"))
sky.set_intensity(0.06)

dome = component("SM_SkySphere", ue.StaticMeshComponent)
panorama = ue.EditorAssetLibrary.load_asset("/Game/HW3/Backdrop/M_DreamSuburb")
if not panorama:
    raise RuntimeError("Missing panoramic sky material")
dome.set_material(0, panorama)
dome.set_editor_property("visible_in_real_time_sky_captures", False)
dome.set_editor_property("affect_dynamic_indirect_lighting", False)
dome.set_editor_property("visible_in_ray_tracing", False)
component("VolumetricCloud", ue.VolumetricCloudComponent).set_visibility(False)

fog = component("ExponentialHeightFog", ue.ExponentialHeightFogComponent)
fog.set_editor_property("fog_density", 0.018)
fog.set_editor_property("fog_inscattering_luminance", ue.LinearColor(0.014, 0.023, 0.045, 1))
by_label["ExponentialHeightFog"].set_actor_location(ue.Vector(0, 0, 10), False, False)

volume = by_label["PostProcessVolume"]
volume.modify()
volume.set_editor_property("unbound", True)
settings = volume.get_editor_property("settings")
for key, value in (("auto_exposure_min_brightness", 2.0), ("auto_exposure_max_brightness", 2.0),
                   ("auto_exposure_bias", 0.0)):
    settings.set_editor_property("override_" + key, True)
    settings.set_editor_property(key, value)
volume.set_editor_property("settings", settings)

changed_actors = [by_label[name] for name in (
    "DirectionalLight", "SkyLight", "SM_SkySphere", "VolumetricCloud", "ExponentialHeightFog", "PostProcessVolume"
)]
beacon_class = ue.load_class(None, "/Script/HW1Mechanics.HWFireBeacon")
for label, xyz in (("HW3_WestFire", (-1150, -630, 2)), ("HW3_EastFire", (1110, 630, 2)),
                   ("HW3_SouthFire", (150, -1390, 2))):
    pos = ue.Vector(*xyz)
    beacon = by_label.get(label)
    if beacon is None:
        beacon = actors.spawn_actor_from_class(beacon_class, pos, ue.Rotator())
    beacon.modify()
    beacon.set_actor_label(label)
    beacon.set_actor_location(pos, False, False)
    beacon.set_editor_property("is_spatially_loaded", False)
    changed_actors.append(beacon)

if not ue.HWEditorSetupLibrary.build_ghost_tree():
    raise RuntimeError("Could not rebuild enemy blackboard and tree")
for path in ("/Game/HW2/AI/BB_Enemy", "/Game/HW2/AI/BT_Enemy"):
    if not ue.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + path)
if not ue.HWEditorSetupLibrary.build_hw2_navigation():
    raise RuntimeError("Navigation did not cover the ghost spawn")
packages = [actor.get_package() for actor in changed_actors]
if not ue.EditorLoadingAndSavingUtils.save_packages(packages, False):
    raise RuntimeError("Could not save HW3 arena actors")
ue.log("HW3_NIGHT_LEVEL_SAVED")
