extends SceneTree
const Core = preload("res://systems/strategy_core.gd")
func _initialize():
	var failures: Array[String] = []
	var item = {"seller":"Nova","price":100,"days":2,"tech":1}
	if Core.sale_error(item, 100, 1, {"Nova":60}, {"Nova":false}) != "": failures.append("valid order")
	if Core.sale_error(item, 100, 1, {"Nova":60}, {"Nova":true}) == "": failures.append("embargo")
	if Core.sale_error(item, 99, 1, {"Nova":60}, {}) == "": failures.append("budget")
	if Core.sale_error(item, 100, 0, {"Nova":60}, {}) == "": failures.append("technology")
	if Core.sale_error(item, 100, 1, {"Nova":59}, {}) == "": failures.append("trust")
	if Core.daily_income(2) != 15000: failures.append("income")
	var orders: Array = [{"name":"Trainer","type":"JET","due":3}]
	var inventory = {"JET":1}
	if not Core.deliver(2, orders, inventory).is_empty(): failures.append("early delivery")
	if Core.deliver(3, orders, inventory).size() != 1 or inventory["JET"] != 2 or not orders.is_empty(): failures.append("delivery")
	if not Core.deliver(4, orders, inventory).is_empty(): failures.append("duplicate delivery")
	for failure in failures: push_error(failure)
	print("Strategy core checks: ", "PASS" if failures.is_empty() else "FAIL")
	quit(0 if failures.is_empty() else 1)
