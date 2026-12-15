extends Node3D
const StrategyCore = preload("res://systems/strategy_core.gd")
const DataValidation = preload("res://systems/data_validation.gd")
const WorldEconomy = preload("res://systems/world_economy.gd")
const CivilAtlas = preload("res://systems/civil_atlas.gd")
const CivilCampaign = preload("res://systems/civil_campaign.gd")
var civil_campaigns: Dictionary = CivilCampaign.defaults()
var world_economies: Dictionary = WorldEconomy.defaults()
var money = 120000
var facilities = {"Hangar":1,"Liman":1,"Fabrika":1,"Araştırma merkezi":1}
var inventory = {"JET":1,"ROKET":2,"GEMI":1}
var orders: Array = []
var reserves = 1000
var relations = {"Nova":55,"Atlas":55,"Meridian":45}
var embargoes = {"Nova":false,"Atlas":false,"Meridian":false}
var headlines: Array = []
var notice = ""
var slot = 1
var globe: Node3D
var map_active = false
var hangar_active = false
var hangar_angle: float = 0.45
var hangar_radius: float = 15.0
var hangar_display: Node3D
var catalog = [{"name":"Aero One","type":"JET","seller":"Atlas","price":40000,"days":2,"tech":0},{"name":"Comet Trainer","type":"ROKET","seller":"Nova","price":18000,"days":1,"tech":0},{"name":"Wave Explorer","type":"GEMI","seller":"Meridian","price":55000,"days":3,"tech":1},{"name":"Aero Two","type":"JET","seller":"Meridian","price":75000,"days":3,"tech":2}]

var day = 1
var trust = 55
var fleet = 1
var research = 0
var research_due: int = 0
var score = 0
var fuel = 100.0
var flight = false
var craft: Node3D
var camera: Camera3D
var world: Node3D
var ui: CanvasLayer
var panel: VBoxContainer
var hud: Label
var rings: Array[Node3D] = []
var wing: Array[Node3D] = []
var rivals: Array[Node3D] = []
var mode = "JET"
var formation = 1
var speed = 40.0
var bank = 0.0
var pitch = 0.0
var chosen = "Nova"
const COUNTRY_NAMES = {"Nova":"Türkiye","Atlas":"Amerika Birleşik Devletleri","Meridian":"Almanya"}
func country_name(id: String) -> String:
	return str(COUNTRY_NAMES.get(id,id))

var event_text = "Dünya gündemi: henüz onaylı paket yok."
func _ready():
	get_window().title = "GLOBAL COMMAND | Development"
	ui = CanvasLayer.new()
	add_child(ui)
	load_game()
	menu()
func clear_ui():
	for n in ui.get_children():
		ui.remove_child(n)
		n.queue_free()
func label(t: String, size: int = 20):
	var l = Label.new()
	l.text = t
	l.add_theme_font_size_override("font_size", size)
	panel.add_child(l)
	return l
func button(t: String, cb: Callable):
	var b = Button.new()
	b.text = t
	b.custom_minimum_size.y = 42
	b.pressed.connect(cb)
	panel.add_child(b)
func page(title: String):
	flight = false
	map_active = false
	hangar_active = false
	if is_instance_valid(world):
		world.queue_free()
		world = null
	clear_ui()
	var bg = ColorRect.new()
	bg.color = Color("101e30")
	bg.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	ui.add_child(bg)
	var scroll = ScrollContainer.new()
	scroll.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	scroll.offset_left = 35
	scroll.offset_top = 20
	scroll.offset_right = -35
	scroll.offset_bottom = -20
	ui.add_child(scroll)
	panel = VBoxContainer.new()
	panel.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	panel.add_theme_constant_override("separation", 12)
	var theme = Theme.new()
	theme.default_font_size = 18
	theme.set_color("font_color", "Label", Color("dce8f4"))
	for state in ["normal", "hover", "pressed", "focus"]:
		var style = StyleBoxFlat.new()
		style.bg_color = Color("22384b") if state == "normal" else Color("31566c")
		style.set_corner_radius_all(8)
		style.content_margin_left = 18
		style.content_margin_right = 18
		style.content_margin_top = 10
		style.content_margin_bottom = 10
		theme.set_stylebox(state, "Button", style)
	panel.theme = theme
	scroll.add_child(panel)
	label("GLOBAL COMMAND", 38)
	label(title, 25)
	var separator = HSeparator.new()
	panel.add_child(separator)
	label("%s  |  Gün %d  |  %d kredi  |  Yakıt %d  |  Teknoloji %d" % [country_name(chosen),day,money,reserves,research],18)
	if not notice.is_empty(): label(notice,16)
	panel.add_child(HSeparator.new())
func dashboard_metric(grid: GridContainer, heading: String, value: String):
	var tile = PanelContainer.new()
	tile.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	var style = StyleBoxFlat.new()
	style.bg_color = Color("192c3e")
	style.set_corner_radius_all(8)
	style.content_margin_left = 16
	style.content_margin_right = 16
	style.content_margin_top = 12
	style.content_margin_bottom = 12
	tile.add_theme_stylebox_override("panel", style)
	grid.add_child(tile)
	var stack = VBoxContainer.new()
	tile.add_child(stack)
	var title_label = Label.new()
	title_label.text = heading
	title_label.modulate = Color("a2bbc9")
	stack.add_child(title_label)
	var number = Label.new()
	number.text = value
	number.add_theme_font_size_override("font_size", 26)
	stack.add_child(number)

func dashboard_action(grid: GridContainer, heading: String, detail: String, callback: Callable):
	var action = Button.new()
	action.text = heading + "\n" + detail
	action.alignment = HORIZONTAL_ALIGNMENT_LEFT
	action.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	action.custom_minimum_size.y = 82
	action.pressed.connect(callback)
	grid.add_child(action)

func menu():
	page("KOMUTA MERKEZİ")
	var metrics = GridContainer.new()
	metrics.columns = 3
	metrics.add_theme_constant_override("h_separation", 10)
	metrics.add_theme_constant_override("v_separation", 10)
	panel.add_child(metrics)
	dashboard_metric(metrics, "HAZİNE", str(money))
	dashboard_metric(metrics, "GÜNLÜK GELİR", "+" + str(StrategyCore.daily_income(int(facilities["Fabrika"]))))
	dashboard_metric(metrics, "YAKIT REZERVİ", str(reserves))
	dashboard_metric(metrics, "ARAÇ SAYISI", str(int(inventory["JET"])+int(inventory["ROKET"])+int(inventory["GEMI"])))
	dashboard_metric(metrics, "BEKLEYEN SİPARİŞ", str(orders.size()))
	dashboard_metric(metrics, "TEKNOLOJİ", "Seviye " + str(research))
	label("YÖNETİM MODÜLLERİ", 20)
	var actions = GridContainer.new()
	actions.columns = 2
	actions.add_theme_constant_override("h_separation", 10)
	actions.add_theme_constant_override("v_separation", 10)
	panel.add_child(actions)
	dashboard_action(actions, "Dünya", "Senaryo küresi", show_globe)
	dashboard_action(actions, "Dünya atlası", "Gerçek ülkeler ve başkentler", civil_atlas_page)
	dashboard_action(actions, "Ekonomi", "Bütçe, takvim ve kaynaklar", economy)
	dashboard_action(actions, "Diplomasi", "Ticari ilişkiler", diplomacy)
	dashboard_action(actions, "Pazar", "Katalog ve siparişler", market)
	dashboard_action(actions, "Tesisler", "Hangar, liman ve üretim", bases)
	dashboard_action(actions, "Araştırma", "Teknoloji geliştirme", technology)
	dashboard_action(actions, "Eğitim arenaları", "Araçlar ve 3B parkurlar", operations)
	dashboard_action(actions, "Dünya gündemi", "Haber ve veri yönetimi", admin)
	dashboard_action(actions, "Kayıtlar", "Oyun kayıt yuvaları", saves)
	dashboard_action(actions, "Kaydet ve çık", "Oturumu sonlandır", func(): save_game(); get_tree().quit())
func civil_atlas_page():
	page("SİVİL DÜNYA ATLASI")
	label("Coğrafi başvuru bilgileri; operasyonlardan bağımsızdır.",16)
	var search = LineEdit.new()
	search.placeholder_text = "Ülke, başkent, bölge veya kod ara"
	panel.add_child(search)
	var results = VBoxContainer.new()
	panel.add_child(results)
	var refresh = func(query: String):
		for child in results.get_children():
			results.remove_child(child)
			child.queue_free()
		for row in CivilAtlas.search(query):
			var entry = Button.new()
			entry.text = "%s | %s | %s | %s" % [row[0],row[1],row[2],row[3]]
			entry.alignment = HORIZONTAL_ALIGNMENT_LEFT
			entry.pressed.connect(civil_profile_page.bind(row))
			results.add_child(entry)
	search.text_changed.connect(refresh)
	button("Komuta merkezine dön",menu)
	refresh.call("")

func civil_profile_page(row: Array):
	page("DÜNYA ATLASI / " + str(row[1]))
	label("Ülke kodu: " + str(row[0]))
	label("Başkent: " + str(row[2]))
	label("Bölge: " + str(row[3]))
	label("Kurgusal sivil oyun profili — gerçek istatistik değildir.",18)
	var profile: Dictionary = civil_campaigns[str(row[0])]
	label("Sivil yönetim günü: %d" % profile.day)
	label("Sivil gelişim: %d / 100" % profile.development)
	label("Eğitim: %d / 100" % profile.education)
	label("Altyapı: %d / 100" % profile.infrastructure)
	label("Sivil bütçe: %d kredi" % profile.treasury)
	for field in ["education","infrastructure","development"]:
		var names = {"education":"Eğitim","infrastructure":"Altyapı","development":"Sivil gelişim"}
		button(str(names[field])+" yatırımı / 10000 kredi",func():
			notice = "Yatırım tamamlandı." if CivilCampaign.invest(profile,field) else "Bütçe yetersiz veya seviye maksimum."
			civil_profile_page(row))
	button("Sivil takvimi 1 gün ilerlet",func():
		CivilCampaign.advance(profile)
		civil_profile_page(row))
	button("Sivil yönetimi kaydet",func():
		save_game()
		civil_profile_page(row))
	button("Atlasa dön",civil_atlas_page)
	button("Komuta merkezine dön",menu)

func advance_day():
	day += 1
	WorldEconomy.advance(world_economies, day)
	money += StrategyCore.daily_income(int(facilities["Fabrika"]))
	reserves += 50
	for delivered in StrategyCore.deliver(day, orders, inventory):
		notice = str(delivered) + " teslim edildi."
	if research_due > 0 and day >= research_due:
		research += 1
		research_due = 0
		notice = "Araştırma tamamlandı: seviye %d" % research
	fleet = inventory["JET"]
func economy():
	page("EKONOMİ")
	label("Günlük gelir: %d kredi | Bekleyen sipariş: %d" % [StrategyCore.daily_income(int(facilities["Fabrika"])),orders.size()])
	for order in orders:
		label("%s: %d gün kaldı" % [order.name,maxi(0,int(order.due)-day)],16)
	if research_due > 0: label("Araştırma: %d gün kaldı" % maxi(0,research_due-day),16)
	button("1 gün ilerlet", func(): advance_day(); economy())
	button("7 gün ilerlet", func():
		for i in range(7): advance_day()
		economy())
	button("100 yakıt satın al / 1000 kredi", func():
		if money >= 1000: money -= 1000; reserves += 100
		economy())
	button("Dünya ekonomilerini karşılaştır", world_economy_page)
	button("Geri", menu)
func world_economy_page():
	page("DÜNYA EKONOMİLERİ / ÖRNEK SENARYO")
	for country in world_economies:
		var state: Dictionary = world_economies[country]
		label("%s | Hazine %d | Günlük gelir %d | Sanayi %d" % [country_name(country),state.treasury,state.income,state.industry],18)
	button("Geri",economy)
func diplomacy():
	page("DİPLOMASİ / ÖRNEK SENARYO")
	label("İlişkiler tamamen oyun verileridir; gerçek politikaları temsil etmez.",16)
	for name in relations:
		label("%s | Güven %d | Ticaret %s" % [country_name(name),relations[name],"kapalı" if embargoes[name] else "açık"])
		button(country_name(name) + " ile ticari görüşme / 5000", func():
			if money >= 5000:
				money -= 5000
				relations[name] = mini(100,int(relations[name])+10)
			diplomacy())
	button("Geri", menu)
func market():
	page("ULUSLARARASI PAZAR")
	for item in catalog:
		label("%s | %s | %d kredi | %d gün | Teknoloji %d" % [item.name,"Kurgusal tedarikçi",item.price,item.days,item.tech],17)
		button("Sipariş ver: " + item.name, func():
			var error = StrategyCore.sale_error(item, money, research, relations, embargoes)
			if not error.is_empty():
				notice = error
			else:
				money -= item.price
				orders.append({"name":item.name,"type":item.type,"due":day+item.days})
				notice = "Sipariş kabul edildi."
			market())
	for o in orders: label("Bekleyen: %s / Gün %d" % [o.name,o.due],16)
	button("Geri", menu)
func bases():
	page("TESİSLER / KURGUSAL YERLEŞKE")
	for name in facilities:
		var cost = int(facilities[name])*15000
		button("%s | Seviye %d | Geliştir: %d" % [name,facilities[name],cost], func():
			if money >= cost: money -= cost; facilities[name] += 1
			bases())
	button("Eğitim aracı üret / 25000 kredi, 3 gün", func():
		if money>=25000 and facilities["Fabrika"]>=2:
			money-=25000
			orders.append({"name":"Yerli eğitim aracı","type":"JET","due":day+3})
		else: notice="Fabrika seviye 2 ve bütçe gerekli."
		bases())
	button("3B tesis inceleme", show_base)
	button("Geri", menu)
func technology():
	page("TEKNOLOJİ")
	label("Seviye 1: Deniz keşif aracı | Seviye 2: Gelişmiş eğitim jeti")
	if research_due > 0:
		label("Araştırma devam ediyor: %d gün kaldı." % maxi(0,research_due-day))
	else:
		var cost: int = 20000 + research * 5000
		var duration: int = maxi(1, 5-int(facilities["Araştırma merkezi"]))
		button("Araştırma başlat / %d kredi / %d gün" % [cost,duration], func():
			if money >= cost and research_due == 0:
				money -= cost
				research_due = day + duration
				notice = "Araştırma başlatıldı."
			else:
				notice = "Araştırma için bütçe yetersiz."
			technology())
	button("Geri", menu)
func operations():
	page("ENVANTER VE EĞİTİM ARENALARI")
	for k in inventory: label("%s: %d" % [k,inventory[k]])
	button("Kol büyüklüğü: %d" % formation, func():
		formation = 1 if formation >= mini(int(inventory["JET"]),4) else formation+1
		operations())
	for k in ["JET","ROKET","GEMI"]:
		button(k + " / 3B eğitim parkuru", func():
			if inventory[k]>0 and reserves>=25:
				reserves-=25
				start_flight(k)
			else: notice="Araç veya yakıt yok."; operations())
	button("Geri", menu)
func admin():
	page("GÜNDEM / VERİ YÖNETİMİ")
	label("Haberler yalnızca bilgi amaçlıdır; arena verilerinden ayrıdır.",16)
	for h in headlines: label(str(h.get("date",""))+" | "+str(h.get("headline",""))+" | "+str(h.get("source","")),16)
	button("Gündem JSON seç", func(): choose_file(false))
	button("Kurgusal diplomasi JSON seç", func(): choose_file(true))
	button("Veri dışa aktar (user://scenario_export.json)", func():
		var f=FileAccess.open("user://scenario_export.json",FileAccess.WRITE)
		if f: f.store_string(JSON.stringify({"relations":relations,"embargoes":embargoes,"headlines":headlines},"\t"))
		notice="Dışa aktarma tamamlandı."; admin())
	button("Veri klasörünü aç", func(): OS.shell_open(ProjectSettings.globalize_path("user://")))
	button("Geri", menu)
func choose_file(scenario: bool):
	var dialog=FileDialog.new()
	dialog.file_mode=FileDialog.FILE_MODE_OPEN_FILE
	dialog.access=FileDialog.ACCESS_FILESYSTEM
	dialog.filters=PackedStringArray(["*.json ; JSON"])
	ui.add_child(dialog)
	dialog.file_selected.connect(func(path):
		var d=JSON.parse_string(FileAccess.get_file_as_string(path))
		if d is Dictionary:
			if scenario:
				for k in relations:
					if d.get("relations",{}) is Dictionary: relations[k]=clampi(int(d.get("relations",{}).get(k,relations[k])),0,100)
					if d.get("embargoes",{}) is Dictionary: embargoes[k]=bool(d.get("embargoes",{}).get(k,embargoes[k]))
			else:
				var merged = DataValidation.merge_news(headlines, d)
				if not merged.ok:
					notice = "Geçersiz haber paketi; mevcut veriler korundu."
					admin()
					return
				headlines = merged.items
				notice = "%d yeni haber eklendi." % int(merged.added)
			if scenario: notice="Seçilen kurgu paketi işlendi."
		else: notice="Geçersiz JSON."
		admin())
	dialog.popup_centered_ratio(0.75)
func saves():
	page("KAYITLAR")
	for i in range(1,4):
		button("Yuva %d kaydet" % i, func(): slot=i; save_game(); notice="Kaydedildi."; saves())
		button("Yuva %d yükle" % i, func():
			if FileAccess.file_exists("user://save_%d.json" % i):
				slot=i
				load_game()
			else: notice="Boş kayıt yuvası."
			saves())
	button("Geri", menu)
func save_game():
	var f=FileAccess.open("user://save_%d.json" % slot,FileAccess.WRITE)
	if f: f.store_string(JSON.stringify({"money":money,"day":day,"research":research,"research_due":research_due,"world_economies":world_economies,"civil_campaigns":civil_campaigns,"chosen":chosen,"facilities":facilities,"inventory":inventory,"orders":orders,"reserves":reserves,"relations":relations,"embargoes":embargoes,"headlines":headlines}))
func load_game():
	var path="user://save_%d.json" % slot
	if FileAccess.file_exists(path):
		var d=JSON.parse_string(FileAccess.get_file_as_string(path))
		if DataValidation.valid_save(d):
			money=int(d.get("money",120000)); day=int(d.get("day",1)); research=int(d.get("research",0)); chosen=str(d.get("chosen","Nova")); reserves=int(d.get("reserves",1000))
			facilities=d.get("facilities",facilities); inventory=d.get("inventory",inventory); orders=d.get("orders",[]); relations=d.get("relations",relations); embargoes=d.get("embargoes",embargoes); headlines=d.get("headlines",[]); fleet=int(inventory["JET"])
			research_due = maxi(0,int(d.get("research_due",0)))
			world_economies = WorldEconomy.restore(d.get("world_economies"))
			civil_campaigns = CivilCampaign.restore(d.get("civil_campaigns"))
			notice = "Kayıt yüklendi."
		else:
			notice = "Kayıt geçersiz; mevcut oyun verileri korundu."
func scene_view():
	clear_ui()
	world=Node3D.new(); add_child(world)
	var sun=DirectionalLight3D.new(); world.add_child(sun); sun.rotation_degrees=Vector3(-35,-45,0); sun.light_energy=1.6
	camera=Camera3D.new(); world.add_child(camera); camera.current=true
	panel=VBoxContainer.new(); ui.add_child(panel); panel.position=Vector2(20,20)
func show_globe():
	scene_view()
	map_active = true
	globe = Node3D.new()
	world.add_child(globe)
	var env = WorldEnvironment.new()
	var settings = Environment.new()
	settings.background_mode = Environment.BG_COLOR
	settings.background_color = Color("071322")
	settings.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	settings.ambient_light_color = Color("b9d8ef")
	settings.ambient_light_energy = 0.65
	env.environment = settings
	world.add_child(env)
	var sphere = SphereMesh.new()
	sphere.radius = 4
	sphere.height = 8
	var planet = mesh(globe,sphere,Vector3.ZERO,Color("235a83"))
	var image = Image.create(512,256,false,Image.FORMAT_RGB8)
	var noise = FastNoiseLite.new()
	noise.seed = 37
	noise.frequency = 0.012
	for y in range(256):
		for x in range(512):
			var lat = PI * (float(y)/255.0 - 0.5)
			var lon = TAU * float(x)/512.0
			var p = Vector3(cos(lat)*cos(lon),sin(lat),cos(lat)*sin(lon))*180.0
			var h = noise.get_noise_3d(p.x,p.y,p.z)
			var color = Color("164c78").lerp(Color("397eab"),clampf(h+0.45,0,1))
			if h > 0.04:
				color = Color("71995e").lerp(Color("b9aa79"),clampf(h*2,0,1))
			if absf(lat)>1.38:
				color = color.lerp(Color("dde8ef"),0.85)
			image.set_pixel(x,y,color)
	var material = planet.material_override as StandardMaterial3D
	material.albedo_color = Color.WHITE
	material.albedo_texture = ImageTexture.create_from_image(image)
	material.roughness = 0.85
	for i in range(12):
		var points = PackedVector3Array()
		for j in range(129):
			var angle = TAU*float(j)/128.0
			var latitude = PI*(float(i+1)/13.0-0.5)
			points.append(Vector3(cos(latitude)*cos(angle),sin(latitude),cos(latitude)*sin(angle))*4.012)
		var lines = ImmediateMesh.new()
		var line_mat = StandardMaterial3D.new()
		line_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		line_mat.albedo_color = Color("507f99")
		lines.surface_begin(Mesh.PRIMITIVE_LINE_STRIP,line_mat)
		for point in points: lines.surface_add_vertex(point)
		lines.surface_end()
		var grid_line = MeshInstance3D.new()
		grid_line.mesh = lines
		globe.add_child(grid_line)
	camera.position = Vector3(0,2,13)
	camera.look_at(Vector3.ZERO)
	label("KURGUSAL DÜNYA",26)
	label("A-D: döndür | W-S: yakınlaş",18)
	label("Yönetim profili: "+country_name(chosen),18)
	for k in relations:
		button(country_name(k) + " / profil",func(): show_country_profile(k))
	button("Geri",menu)

func show_country_profile(country: String):
	page("DEVLET PROFİLİ / "+country_name(country))
	label("Örnek senaryo: göstergeler gerçek ülke istatistikleri değildir.",18)
	var state: Dictionary = world_economies[country]
	label("Sivil ekonomi | Hazine: %d | Günlük gelir: %d" % [state.treasury,state.income])
	label("Nüfus: %d milyon | Sanayi seviyesi: %d" % [state.population,state.industry])
	label("Ticari güven: %d / 100" % int(relations[country]))
	label("Ticaret: "+("Kapalı" if embargoes[country] else "Açık"))
	label("Bu seçim mevcut kayıtlı kaynakları değiştirmez.",16)
	button("Yönetim profili olarak seç",func():
		chosen = country
		notice = "Yönetim profili seçildi."
		menu())
	button("Dünya küresine dön",show_globe)
	button("Komuta merkezine dön",menu)
func show_base():
	scene_view()
	hangar_active = true
	hangar_angle = 0.45
	hangar_radius = 15.0
	var env = WorldEnvironment.new()
	var settings = Environment.new()
	settings.background_mode = Environment.BG_COLOR
	settings.background_color = Color("152331")
	settings.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	settings.ambient_light_color = Color("c2d5ed")
	settings.ambient_light_energy = 0.65
	env.environment = settings
	world.add_child(env)
	box(world,Vector3(32,0.4,34),Vector3(0,-0.2,0),Color("414c56"))
	box(world,Vector3(32,8,0.35),Vector3(0,4,-16),Color("596b7a"))
	for side in [-1,1]:
		box(world,Vector3(0.35,8,30),Vector3(side*15.8,4,0),Color("657685"))
		for i in range(5):
			box(world,Vector3(0.4,8,0.5),Vector3(side*15.3,4,-12+i*6),Color("313f4c"))
	for i in range(5):
		box(world,Vector3(30,0.35,0.5),Vector3(0,8,-12+i*6),Color("7c8b96"))
		var light = OmniLight3D.new()
		light.position = Vector3(0,7,-12+i*6)
		light.light_energy = 2.0
		light.omni_range = 18
		world.add_child(light)
		for side in [-1,1]:
			box(world,Vector3(0.12,0.025,4),Vector3(side*5,0.025,-12+i*6),Color("e4b94e"))
	for i in range(4):
		box(world,Vector3(2.2,1.5,1.1),Vector3(-12+i*3,0.75,-13),Color("354959"))
	var platform = CylinderMesh.new()
	platform.top_radius = 5.0
	platform.bottom_radius = 5.0
	platform.height = 0.25
	mesh(world,platform,Vector3(0,0.125,0),Color("26333f"))
	hangar_display = Node3D.new()
	world.add_child(hangar_display)
	hangar_display.position.y = 1.1
	show_hangar_model(true)
	update_hangar_camera()
	label("3B ARAÇ SERGİ HANGARI",24)
	label("A-D: kamera döndür | W-S: yakınlaş / uzaklaş",17)
	button("Eğitim uçağını incele",func(): show_hangar_model(true))
	button("Araştırma roketini incele",func(): show_hangar_model(false))
	button("Geri",bases)

func show_hangar_model(jet: bool):
	for child in hangar_display.get_children():
		hangar_display.remove_child(child)
		child.queue_free()
	var model = vehicle(hangar_display,jet,Color("dce5ee"))
	# Static exhibition: remove the animated-looking exhaust mesh.
	var children = model.get_children()
	if not children.is_empty():
		var exhaust = children.back()
		model.remove_child(exhaust)
		exhaust.queue_free()

func update_hangar_camera():
	camera.position = Vector3(sin(hangar_angle)*hangar_radius,4.8,cos(hangar_angle)*hangar_radius)
	camera.look_at(Vector3(0,1.2,0))

func mesh(parent: Node3D, m: Mesh, pos: Vector3, color: Color):
	var n = MeshInstance3D.new()
	n.mesh = m
	var mat = StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.48
	n.material_override = mat
	parent.add_child(n)
	n.position = pos
	return n
func box(parent: Node3D, size: Vector3, pos: Vector3, color: Color):
	var m = BoxMesh.new(); m.size = size
	return mesh(parent,m,pos,color)
func model_section(parent: Node3D, radius_a: float, radius_b: float, length: float, z: float, tint: Color):
	var section = CylinderMesh.new()
	section.top_radius = radius_a
	section.bottom_radius = radius_b
	section.height = length
	section.radial_segments = 48
	var part = mesh(parent,section,Vector3(0,0,z),tint)
	part.rotation.x = -PI/2
	var material = part.material_override as StandardMaterial3D
	material.metallic = 0.55
	material.roughness = 0.32
	return part

func vehicle(parent: Node3D, jet: bool, color: Color):
	var root = Node3D.new()
	parent.add_child(root)
	model_section(root,0.49,0.65,4.0,0.0,color)
	model_section(root,0.0,0.49,1.7,-2.85,color)
	model_section(root,0.65,0.42,0.65,2.325,Color("586674"))
	for z in [-1.6,1.5]:
		model_section(root,0.53 if z<0 else 0.65,0.53 if z<0 else 0.65,0.12,z,Color("415563"))
	if jet:
		for side in [-1,1]:
			var wing_part = box(root,Vector3(2.6,0.13,1.15),Vector3(side*1.4,0,0.45),color)
			wing_part.rotation.y = side*0.28
			var tail = box(root,Vector3(1.1,0.12,0.7),Vector3(side*0.75,0,1.75),color)
			tail.rotation.y = side*0.3
		box(root,Vector3(0.14,1.3,0.85),Vector3(0,0.64,1.5),color)
		var canopy = SphereMesh.new()
		canopy.radius = 0.5
		canopy.height = 1.0
		var glass = mesh(root,canopy,Vector3(0,0.42,-1),Color("244c65"))
		glass.scale = Vector3(0.72,0.72,1.8)
		var glass_mat = glass.material_override as StandardMaterial3D
		glass_mat.metallic = 0.45
		glass_mat.roughness = 0.15
	else:
		for i in range(4):
			var holder = Node3D.new()
			root.add_child(holder)
			holder.rotation.z = float(i)*PI/2
			box(holder,Vector3(0.12,0.65,0.7),Vector3(0,0.75,1.5),color)
	model_section(root,0.42,0.40,0.22,2.75,Color("202a32"))
	var exhaust = CylinderMesh.new()
	exhaust.top_radius = 0.02
	exhaust.bottom_radius = 0.31
	exhaust.height = 1.5
	var e = mesh(root,exhaust,Vector3(0,0,3.6),Color("71dcff"))
	e.name = "ExhibitionHiddenGlow"
	e.rotation.x = PI/2
	var mat = e.material_override as StandardMaterial3D
	mat.emission_enabled = true
	mat.emission = Color("42bbff")
	mat.emission_energy_multiplier = 2.0
	return root

func start_flight(m: String):
	clear_ui(); mode = m; score = 0; fuel = 100; speed = 40; bank = 0; pitch = 0
	rings.clear(); wing.clear(); rivals.clear()
	world = Node3D.new(); add_child(world)
	var env = WorldEnvironment.new(); var settings = Environment.new(); var sky = Sky.new(); sky.sky_material = ProceduralSkyMaterial.new(); settings.background_mode = Environment.BG_SKY; settings.sky = sky; settings.ambient_light_source = Environment.AMBIENT_SOURCE_SKY; env.environment = settings; world.add_child(env)
	var sun = DirectionalLight3D.new(); world.add_child(sun); sun.rotation_degrees = Vector3(-45,-30,0); sun.light_energy = 1.2; sun.shadow_enabled = true
	box(world,Vector3(1200,2,2400),Vector3(0,-1,-1000),Color("6b934c"))
	box(world,Vector3(12,0.15,100),Vector3(0,0.1,0),Color("3d4550"))
	var rng = RandomNumberGenerator.new(); rng.seed = 85
	for i in range(55):
		var hill = SphereMesh.new(); hill.radius = 1; hill.height = 2
		var h = mesh(world,hill,Vector3(rng.randf_range(100,460)*(1 if i%2==0 else -1),-10,-i*35),Color("52764b")); h.scale = Vector3(rng.randf_range(45,95),rng.randf_range(30,90),80)
	for i in range(8):
		var torus = TorusMesh.new(); torus.inner_radius = 10; torus.outer_radius = 11
		var r = mesh(world,torus,Vector3(sin(i*1.6)*30,18+sin(i)*7,-100-i*150),Color("ffd36a")); r.rotation.x = PI/2; rings.append(r)
	craft = vehicle(world,m=="JET",Color("dce5ee")); craft.position = Vector3(0,18,0)
	if m=="GEMI":
		craft.queue_free()
		craft=Node3D.new(); world.add_child(craft)
		box(craft,Vector3(4,1.2,10),Vector3.ZERO,Color("b7c2c9"))
		box(craft,Vector3(2.5,2,3),Vector3(0,1.5,0),Color("e0e7eb"))
		craft.position=Vector3(0,18,0)
		box(world,Vector3(1200,1,2400),Vector3(0,16,-1000),Color("327ea5"))
		for r in rings: r.position.y=18
	if m == "JET":
		for i in range(formation-1):
			wing.append(vehicle(world,true,Color("8db8d2")))
		for i in range(3):
			var rival = vehicle(world,true,Color("dd875a")); rival.position = Vector3(-30+i*30,25,-240-i*180); rivals.append(rival)
	camera = Camera3D.new(); world.add_child(camera); camera.current = true; camera.fov = 75; camera.far = 3000
	camera.position = craft.position + Vector3(0,5,13)
	camera.look_at(craft.position + Vector3(0,0,-20))
	hud = Label.new(); hud.position = Vector2(20,20); hud.add_theme_font_size_override("font_size",22); ui.add_child(hud)
	flight = true
func _physics_process(dt):
	if hangar_active and is_instance_valid(hangar_display):
		hangar_angle += dt*(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)))
		hangar_radius = clampf(hangar_radius + dt*7*(float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W))),6,15)
		update_hangar_camera()
	if map_active and is_instance_valid(globe):
		globe.rotation.y += dt*(0.12+float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)))
		camera.position.z=clampf(camera.position.z+dt*5*(float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W))),9,20)
		camera.look_at(Vector3.ZERO)
	if not flight: return
	if Input.is_physical_key_pressed(KEY_ESCAPE): finish(false); return
	var x = float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A))
	var y = float(Input.is_physical_key_pressed(KEY_W))-float(Input.is_physical_key_pressed(KEY_S))
	bank = lerpf(bank,-x*0.65,dt*4)
	pitch = lerpf(pitch,y*0.42-(0.18 if mode=="ROKET" else 0.0),dt*4)
	craft.rotation = Vector3(pitch,0,bank)
	speed = lerpf(speed,70.0 if Input.is_physical_key_pressed(KEY_SHIFT) else 40.0,dt*2)
	craft.position += Vector3(x*30,0.0 if mode=="GEMI" else sin(pitch)*speed,-speed)*dt
	fuel -= dt*(1.8 if Input.is_physical_key_pressed(KEY_SHIFT) else 1.0)
	camera.position = camera.position.lerp(craft.position+Vector3(0,5,13),minf(1,dt*7)); camera.look_at(craft.position+Vector3(0,0,-12))
	for i in range(wing.size()):
		wing[i].position = craft.position+Vector3((1 if i%2==0 else -1)*(7+i*3),0,5+i*2); wing[i].rotation = craft.rotation
	for r in rings.duplicate():
		if craft.position.distance_to(r.position)<8:
			score += 100; rings.erase(r); r.queue_free()
	for r in rivals:
		r.position.x = sin(Time.get_ticks_msec()*0.001+r.position.z)*45
		if craft.position.distance_to(r.position)<5: fuel -= dt*12
	hud.text = "%s | Puan %d | Yakıt %.0f%% | İrtifa %.0f | Hız %.0f\nWASD: uçuş  Shift: hız  ESC: çıkış\nAltın enerji halkalarından geç • Turuncu dronelardan uzak dur" % [mode,score,fuel,craft.position.y,speed]
	if fuel<=0 or craft.position.y<1 or absf(craft.position.x)>550: finish(false)
	elif rings.is_empty() or craft.position.z < -1300: finish(rings.is_empty())
func finish(win: bool):
	money += score*20 + (15000 if win else 0)
	notice = "Arena sonucu: %d puan | %s" % [score,"Tamamlandı" if win else "Sona erdi"]
	save_game(); menu()
