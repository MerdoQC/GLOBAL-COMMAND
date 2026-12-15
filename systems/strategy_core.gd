extends RefCounted
# Fictional game economy; no real operational data.
static func sale_error(item: Dictionary, money: int, research: int, relations: Dictionary, embargoes: Dictionary) -> String:
	var seller: String = str(item.get("seller", ""))
	if not relations.has(seller) or bool(embargoes.get(seller, false)) or int(relations.get(seller, 0)) < 60:
		return "Satış reddedildi: ticari güven veya ambargo."
	if int(item.get("price", 0)) <= 0 or int(item.get("days", 0)) <= 0:
		return "Geçersiz katalog kaydı."
	if money < int(item["price"]) or research < int(item.get("tech", 0)):
		return "Bütçe veya teknoloji yetersiz."
	return ""

static func daily_income(factories: int) -> int:
	return 12000 + maxi(0, factories) * 1500

static func deliver(day: int, orders: Array, inventory: Dictionary) -> Array:
	var delivered: Array = []
	for order in orders.duplicate():
		if int(order.get("due", day + 1)) <= day and inventory.has(order.get("type", "")):
			var kind: String = str(order["type"])
			inventory[kind] = int(inventory[kind]) + 1
			delivered.append(str(order["name"]))
			orders.erase(order)
	return delivered
