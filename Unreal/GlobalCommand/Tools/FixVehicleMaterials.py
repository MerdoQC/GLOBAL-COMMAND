# Makes sure vehicle meshes are visible: logs each material's blend mode, turns non-glass translucent
# materials opaque, and turns Nanite off on these (low-poly) vehicle meshes.
import unreal

def blend_of(m):
    try:
        if isinstance(m, unreal.MaterialInstanceConstant):
            o = m.get_editor_property("base_property_overrides")
            if o.get_editor_property("override_blend_mode"):
                return o.get_editor_property("blend_mode")
            p = m.get_editor_property("parent")
            return blend_of(p) if p else None
        return m.get_editor_property("blend_mode")
    except Exception as e:
        return "?%s" % e

def make_opaque(m):
    if isinstance(m, unreal.MaterialInstanceConstant):
        o = m.get_editor_property("base_property_overrides")
        o.set_editor_property("override_blend_mode", True)
        o.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
        m.set_editor_property("base_property_overrides", o)
    else:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    unreal.EditorAssetLibrary.save_loaded_asset(m)

fixed = 0
for root in ("/Game/Vehicles", "/Game/Exhibition"):
    if not unreal.EditorAssetLibrary.does_directory_exist(root):
        continue
    for path in unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False):
        a = unreal.EditorAssetLibrary.load_asset(path)
        if not isinstance(a, unreal.StaticMesh):
            continue
        dirty = False
        for slot in a.static_materials:
            m = slot.material_interface
            if not m:
                unreal.log_warning("GC-MAT %s slot %s has NO material" % (path, slot.material_slot_name))
                continue
            b = blend_of(m)
            unreal.log("GC-MAT %s slot=%s mat=%s blend=%s" % (path, slot.material_slot_name, m.get_path_name(), b))
            if b is not None and str(b) not in ("BlendMode.BLEND_OPAQUE", "BlendMode.BLEND_MASKED") and "glass" not in m.get_name().lower() and "glaz" not in m.get_name().lower():
                try:
                    make_opaque(m); fixed += 1
                    unreal.log("GC-MAT   -> set OPAQUE: %s" % m.get_name())
                except Exception as e:
                    unreal.log_warning("GC-MAT   could not fix %s: %s" % (m.get_name(), e))
        try:
            ns = a.get_editor_property("nanite_settings")
            if ns.get_editor_property("enabled"):
                ns.set_editor_property("enabled", False)
                a.set_editor_property("nanite_settings", ns)
                dirty = True
        except Exception as e:
            unreal.log_warning("GC-MAT nanite %s: %s" % (path, e))
        if dirty:
            unreal.EditorAssetLibrary.save_loaded_asset(a)
unreal.log("GC-MAT done, %d materials made opaque" % fixed)
