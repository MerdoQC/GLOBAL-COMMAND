extends RefCounted
const Atlas = preload("res://systems/civil_atlas.gd")
static func defaults() -> Dictionary:
	var result: Dictionary = {}
	for row in Atlas.COUNTRIES:
		var p: Dictionary = Atlas.scenario_profile(row[0])
		result[row[0]] = {"treasury":p.treasury,"education":p.education,"infrastructure":p.infrastructure,"development":p.development,"day":1}
	return result

static func restore(raw: Variant) -> Dictionary:
	var result = defaults()
	if not raw is Dictionary: return result
	for code in result:
		var entry = raw.get(code)
		if not entry is Dictionary: continue
		for key in result[code]:
			var v = entry.get(key)
			if (v is int or v is float) and v >= 0 and v <= 1000000000000 and v == floor(v):
				if key in ["education","infrastructure","development"] and v > 100: continue
				if key == "day" and v < 1: continue
				result[code][key] = int(v)
	return result

static func invest(state: Dictionary, field: String) -> bool:
	if field not in ["education","infrastructure","development"]: return false
	if int(state[field]) >= 100 or int(state.treasury) < 10000: return false
	state.treasury = int(state.treasury) - 10000
	state[field] = mini(100,int(state[field])+5)
	return true

static func advance(state: Dictionary) -> void:
	state.day = int(state.day)+1
	state.treasury = int(state.treasury)+1000+int(state.development)*50
