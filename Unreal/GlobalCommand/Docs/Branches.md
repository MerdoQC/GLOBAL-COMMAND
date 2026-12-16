# Dal haritası (2026-12-16)

Unreal dallari tek dogrusal zincir halinde birbirinin devami; hepsi `preview/sunset-flight` icinde:

    develop/strategy-core -> preview/coastal-graphics -> preview/native-drive
      -> preview/arenas-01 -> preview/arenas-02 -> preview/sunset-flight -> air-combat -> develop/unified

- `main`: eski Godot prototipi (3 commit, ayri gecmis). `develop/unified` icinde `-s ours` ile birlestirildi,
  yani gecmisi dahil, dosyalar sunset-flight surumunde (daha yeni, tests/ ve systems/ dahil).
- `air-combat`: tank arenasi (GCombat), hava arenasi (GAirCombat), taktik prototip (GBattle).
- `develop/unified`: yukaridakilerin hepsi + performans duzeltmeleri (Config/*.ini, GVehicleVisual log, OptimizeForUE)
  + tanilama araclari (Tools/Run-Diagnostics.ps1, FixVehicleMaterials.py, EnableCpuAccess.py).

Derleme/calistirma: `Unreal/GlobalCommand/Air.bat`, `Combat.bat`, `Battle.bat`, `Diagnostics.bat`.

Bilinen acik konular:
- Bu dalda yazilan Combat/Air/Battle kodu Unreal'da henuz derlenmedi.
- 32 FBX/blend dosyasi .gitattributes (LFS) kuralina ragmen ham commit'lenmis; yerelde hep " M" gorunur. `git add .` KULLANMA.
- Fab paketleri (FC_Coastal_Landscape, RealisticDesertPack, ...) git disinda, her makinede ayri kurulur.
- Deniz arenasi: kiyi haritasi 8-9 fps (Arc 140V), hafif ozel deniz gorsel olarak begenilmedi.
