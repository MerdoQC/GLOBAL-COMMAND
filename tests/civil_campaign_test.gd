extends SceneTree
const Campaign = preload("res://systems/civil_campaign.gd")
func _initialize():
	var errors: Array[String] = []
	var states = Campaign.defaults()
	if states.size() != 195: errors.append("country count")
	var first: Dictionary = states["TR"]
	var other: Dictionary = states["US"].duplicate(true)
	var balance = first.treasury
	if not Campaign.invest(first,"education") or first.treasury != balance-10000: errors.append("investment")
	if states["US"] != other: errors.append("independence")
	var previous = first.day
	Campaign.advance(first)
	if first.day != previous+1: errors.append("calendar")
	var restored = Campaign.restore(JSON.parse_string(JSON.stringify(states)))
	if restored["TR"] != first or restored.size() != 195: errors.append("save roundtrip")
	first.treasury = 0
	if Campaign.invest(first,"education"): errors.append("insufficient balance")
	for e in errors: push_error(e)
	print("Civil campaign: ", "PASS" if errors.is_empty() else "FAIL")
	quit(0 if errors.is_empty() else 1)
