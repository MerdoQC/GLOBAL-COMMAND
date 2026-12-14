"""Run in Unreal Editor on a working copy of a map. No automatic save."""
import unreal

PROFILES = {
    "Desert_H": ("Ground", "Air"),
    "CitySample": ("Ground", "Air"),
    "ElectricDreams": ("Ground",),
    "Valley": ("Ground", "Air"),
    "Coastal": ("Sea", "Air"),
}

def bind(site, mode):
    if mode not in PROFILES.get(site, ()):
        raise ValueError(PROFILES)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    selected = actors.get_selected_level_actors()
    if len(selected) != 1 or not isinstance(selected[0], unreal.TargetPoint):
        raise ValueError("Select one Target Point for the vehicle origin.")
    point = selected[0]
    valid = {"GC."+name+"."+mode for name in PROFILES}
    for actor in actors.get_all_level_actors():
        if actor != point and isinstance(actor, unreal.TargetPoint) and valid.intersection(map(str,actor.tags)):
            raise ValueError("Another loaded Target Point already owns this mode.")
    if site == "Coastal" and mode in ("Air", "Sea"):
        other = "Sea" if mode == "Air" else "Air"
        if any(str(tag).endswith("."+other) for tag in point.tags if str(tag).startswith("GC.")):
            raise ValueError("Use separate points for a custom flight altitude and sea level.")
    tag = "GC."+site+"."+mode
    with unreal.ScopedEditorTransaction("Bind Global Command scene"):
        point.modify()
        point.set_editor_property("tags", [x for x in point.tags if str(x) not in valid]+[unreal.Name(tag)])
    unreal.log("Bound "+tag+" — review and save the level.")

if __name__ == "__main__":
    unreal.log("Use ready_scene.bind('CitySample','Ground') on a selected Target Point.")

SLOTS = ("Aero_A100", "Aero_A200", "Terra_T60", "Terra_T80", "Maris_M40", "Maris_M70")

def vehicle_path(slot):
    if slot not in SLOTS:
        raise ValueError(SLOTS)
    return f"/Game/Vehicles/{slot}/SM_{slot}"

def bind_vehicle(slot):
    """Duplicate a selected local static mesh. Never replace existing content."""
    path = vehicle_path(slot)
    assets = unreal.EditorUtilityLibrary.get_selected_assets()
    if len(assets) != 1 or not isinstance(assets[0], unreal.StaticMesh):
        raise ValueError("Select one Static Mesh in the Content Browser.")
    lib = unreal.EditorAssetLibrary
    if lib.does_asset_exist(path):
        raise FileExistsError(path)
    copy = lib.duplicate_asset(assets[0].get_path_name(), path)
    if not copy:
        raise RuntimeError("Failed to duplicate " + path)
    unreal.log("Review mesh and materials before saving: " + path)
    return copy

def static_decor():
    """Make only the selected set pieces visible throughout the match."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    selected = actors.get_selected_level_actors()
    if not selected or not all(isinstance(a, unreal.StaticMeshActor) for a in selected):
        raise ValueError("Select only placed Static Mesh Actors.")
    with unreal.ScopedEditorTransaction("Global Command static decor"):
        for actor in selected:
            actor.modify()
            tags = [x for x in actor.tags if str(x) not in {"GC.Alert","GC.ConflictFX","GC.StaticDecor"}]
            actor.set_editor_property("tags", tags + [unreal.Name("GC.StaticDecor")])
            actor.set_actor_hidden_in_game(False)

def report():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    tags = [str(t) for a in actors if isinstance(a, unreal.TargetPoint) for t in a.tags]
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    desert = world and world.get_name() == "Desert_H"
    for mode in ("Ground", "Air", "Sea"):
        choices = ["GC."+site+"."+mode for site, modes in PROFILES.items() if mode in modes]
        found = [tag for tag in tags if tag in choices]
        if len(found)==1:
            unreal.log(mode+" : "+found[0])
        elif not found and mode == "Air" and tags.count("GC.Coastal.Sea") == 1:
            unreal.log("Air : Coastal, derived from sea marker")
        elif not found and desert and mode != "Sea":
            unreal.log(mode+" : Desert_H automatic terrain probe on play")
        else:
            unreal.log_warning(mode+" : "+("duplicate anchors" if found else "practice field"))
    for slot in SLOTS:
        path = vehicle_path(slot)
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            unreal.log(path)
        else:
            unreal.log_warning("Missing mesh: "+path)
