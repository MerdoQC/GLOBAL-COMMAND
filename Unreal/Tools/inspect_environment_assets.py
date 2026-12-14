"""Run inside Unreal Editor Python; inventory imported environment packages without modifying assets."""
import unreal
import json
import os

registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
classes = {"World", "StaticMesh", "Material", "MaterialInstanceConstant", "Texture2D", "Blueprint"}
result = {"project": unreal.Paths.project_dir(), "maps": [], "folders": {}, "candidates": []}
for asset in registry.get_assets_by_path("/Game", recursive=True):
    kind = str(asset.asset_class_path.asset_name)
    if kind not in classes:
        continue
    package = str(asset.package_name)
    parts = package.split("/")
    root = "/".join(parts[:3])
    counts = result["folders"].setdefault(root, {})
    counts[kind] = counts.get(kind, 0) + 1
    if kind == "World":
        result["maps"].append(package)
    if kind in ("World", "StaticMesh", "MaterialInstanceConstant", "Blueprint") and any(
        term in package.lower() for term in ("coast", "california", "desert", "water", "ocean", "neon", "parallax", "landscape", "hangar")
    ):
        result["candidates"].append({"package": package, "class": kind})
result["maps"].sort()
result["candidates"].sort(key=lambda item: item["package"])
target = os.path.join(unreal.Paths.project_saved_dir(), "EnvironmentInventory.json")
os.makedirs(os.path.dirname(target), exist_ok=True)
with open(target, "w", encoding="utf-8") as out:
    json.dump(result, out, indent=2, ensure_ascii=False)
unreal.log("GLOBAL COMMAND environment inventory: " + target)
