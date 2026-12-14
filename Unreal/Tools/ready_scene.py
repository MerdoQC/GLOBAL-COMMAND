"""Run in Unreal Editor on a working copy of a map. No automatic save."""
import unreal

PROFILES = {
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
    tag = "GC."+site+"."+mode
    with unreal.ScopedEditorTransaction("Bind Global Command scene"):
        point.modify()
        point.set_editor_property("tags", [x for x in point.tags if str(x) not in valid]+[unreal.Name(tag)])
    unreal.log("Bound "+tag+" — review and save the level.")

if __name__ == "__main__":
    unreal.log("Use ready_scene.bind('CitySample','Ground') on a selected Target Point.")
