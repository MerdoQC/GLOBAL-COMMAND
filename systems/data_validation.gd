extends RefCounted
# Validate imported public news independently of fictional gameplay.
static func merge_news(existing: Array, payload: Dictionary) -> Dictionary:
	var incoming = payload.get("headlines", [payload])
	if not incoming is Array:
		return {"ok": false, "items": existing, "added": 0}
	var result: Array = existing.duplicate(true)
	var seen: Dictionary = {}
	for item in result:
		if item is Dictionary:
			seen[JSON.stringify([item.get("date"), item.get("headline"), item.get("source")])] = true
	var added: int = 0
	for item in incoming:
		if not item is Dictionary:
			return {"ok": false, "items": existing, "added": 0}
		var clean: Dictionary = {}
		for field in ["date", "headline", "source"]:
			if not item.get(field) is String or str(item[field]).strip_edges().is_empty():
				return {"ok": false, "items": existing, "added": 0}
			clean[field] = str(item[field]).strip_edges()
		var key: String = JSON.stringify([clean.date, clean.headline, clean.source])
		if not seen.has(key):
			seen[key] = true
			result.append(clean)
			added += 1
	return {"ok": true, "items": result, "added": added}

static func valid_save(data: Variant) -> bool:
	if not data is Dictionary:
		return false
	for key in ["money", "day", "research", "reserves"]:
		var value = data.get(key)
		if not (value is int or value is float) or value < 0 or value != floor(value):
			return false
	if data.day < 1:
		return false
	for key in ["facilities", "inventory", "relations", "embargoes"]:
		if not data.get(key) is Dictionary:
			return false
	for key in ["Hangar", "Liman", "Fabrika", "Araştırma merkezi"]:
		var value = data.facilities.get(key)
		if not (value is int or value is float) or value < 1:
			return false
	for key in ["JET", "ROKET", "GEMI"]:
		var value = data.inventory.get(key)
		if not (value is int or value is float) or value < 0:
			return false
	for key in ["Nova", "Atlas", "Meridian"]:
		var value = data.relations.get(key)
		if not (value is int or value is float) or value < 0 or value > 100:
			return false
		if not data.embargoes.get(key) is bool:
			return false
	if not data.get("orders") is Array or not data.get("headlines") is Array:
		return false
	for order in data.orders:
		if not order is Dictionary or not order.get("name") is String or not data.inventory.has(order.get("type")):
			return false
		var due = order.get("due")
		if not (due is int or due is float) or due < 1:
			return false
	for item in data.headlines:
		if not item is Dictionary:
			return false
	return true
