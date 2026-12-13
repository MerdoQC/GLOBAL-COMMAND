extends RefCounted
# Read-only civilian reference catalog; not linked to arena coordinates or vehicle trade.
const COUNTRIES = [["TR","Türkiye","Ankara","Asya / Avrupa"],["US","Amerika Birleşik Devletleri","Washington, DC","Kuzey Amerika"],["DE","Almanya","Berlin","Avrupa"],["GB","Birleşik Krallık","Londra","Avrupa"],["FR","Fransa","Paris","Avrupa"],["IT","İtalya","Roma","Avrupa"],["ES","İspanya","Madrid","Avrupa"],["GR","Yunanistan","Atina","Avrupa"],["JP","Japonya","Tokyo","Asya"],["CN","Çin","Pekin","Asya"],["IN","Hindistan","Yeni Delhi","Asya"],["KR","Güney Kore","Seul","Asya"],["BR","Brezilya","Brasília","Güney Amerika"],["CA","Kanada","Ottawa","Kuzey Amerika"],["AU","Avustralya","Canberra","Okyanusya"],["EG","Mısır","Kahire","Afrika / Asya"],["ZA","Güney Afrika","Pretoria (idari)","Afrika"],["MX","Meksika","Meksiko","Kuzey Amerika"],["NZ","Yeni Zelanda","Wellington","Okyanusya"],["AR","Arjantin","Buenos Aires","Güney Amerika"],["IR","İran","Tahran","Asya"],["IL","İsrail","Kudüs (statüsü ihtilaflı)","Asya"],["UZ","Özbekistan","Taşkent","Asya"],["KZ","Kazakistan","Astana","Asya / Avrupa"],["RU","Rusya","Moskova","Avrupa / Asya"]]
static func search(query: String) -> Array:
	var result: Array = []
	var term = query.strip_edges().to_lower()
	for row in COUNTRIES:
		if term.is_empty() or str(row).to_lower().contains(term):
			result.append(row.duplicate())
	return result
