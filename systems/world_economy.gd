extends RefCounted
# All values are fictional civilian economic game statistics.
static func defaults() -> Dictionary:
	return {
		"Nova":{"treasury":180000,"income":12500,"population":8,"industry":2},
		"Atlas":{"treasury":250000,"income":16000,"population":12,"industry":3},
		"Meridian":{"treasury":140000,"income":10000,"population":6,"industry":1}
	}

static func restore(raw: Variant) -> Dictionary:
	var result = defaults()
	if not raw is Dictionary:
		return result
	for country in result:
		var entry = raw.get(country)
		if not entry is Dictionary:
			continue
		for key in result[country]:
			var value = entry.get(key)
			if (value is int or value is float) and value >= 0 and value <= 1000000000000:
				result[country][key] = int(value)
	return result

static func advance(states: Dictionary, day: int) -> void:
	for country in states:
		var state: Dictionary = states[country]
		state.treasury = int(state.treasury) + int(state.income)
		if day % 14 == 0 and state.treasury >= 100000:
			state.treasury -= 50000
			state.industry += 1
			state.income += 1000
