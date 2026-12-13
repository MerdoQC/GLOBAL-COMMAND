extends SceneTree
const Validation = preload("res://systems/data_validation.gd")
func _initialize():
	var failures: Array[String] = []
	var news = {"date":"2026-01-01","headline":"Example","source":"Example source"}
	var first = Validation.merge_news([], {"headlines":[news,news]})
	if not first.ok or first.added != 1 or first.items.size() != 1: failures.append("deduplication")
	var second = Validation.merge_news(first.items, {"headlines":[news,{"headline":"invalid"}]})
	if second.ok or second.items.size() != 1 or second.added != 0: failures.append("atomic rejection")
	var save = {"money":120000,"day":1,"research":0,"reserves":1000,"facilities":{"Hangar":1,"Liman":1,"Fabrika":1,"Araştırma merkezi":1},"inventory":{"JET":1,"ROKET":2,"GEMI":1},"relations":{"Nova":55,"Atlas":55,"Meridian":45},"embargoes":{"Nova":false,"Atlas":false,"Meridian":false},"orders":[],"headlines":[]}
	if not Validation.valid_save(save): failures.append("valid save")
	save.money = -1
	if Validation.valid_save(save): failures.append("negative balance")
	save.money = 100
	save.inventory.erase("JET")
	if Validation.valid_save(save): failures.append("missing inventory")
	for failure in failures: push_error(failure)
	print("Data validation checks: ", "PASS" if failures.is_empty() else "FAIL")
	quit(0 if failures.is_empty() else 1)
