# Hazır sahneler

Paket içerikleri depoya dahil değildir. Epic/Fab hesabından edinilen örnek projelerin kopyalarında çalışın. Sürüm ve eklentileri doğrulayın. Kullanacağınız içeriği bağımlılıklarıyla taşıyın. Örnek projelerin oyun kodunu veya GameMode ayarını aynen taşımayın. Fab kaynak dosyalarını herkese açık depoya koymayın.

| Paket | Harita içindeki Target Point için Actor Tags |
|---|---|
| City Sample | GC.CitySample.Ground veya GC.CitySample.Air |
| Electric Dreams Env | GC.ElectricDreams.Ground |
| Valley of the Ancient | GC.Valley.Ground veya GC.Valley.Air |
| California Coastal Landscape | GC.Coastal.Air veya GC.Coastal.Sea |

1. GlobalCommand içinde sahnenin kopyasını açın. World Settings içinden GCommandMode seçin. World Partition kullanılıyorsa işaretleri ve test çevresini yüklü tutun. Target Point için Is Spatially Loaded kapalı olmalı.
2. Her mod için tek Target Point yerleştirin. Etiketi Actor Tags alanına yazın. Alternatif olarak Unreal Python konsolunda import sys, ready_scene öncesi Tools yolunu ekleyin.

```python
import unreal, sys, os
sys.path.insert(0, os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "..", "Tools")))
import ready_scene
ready_scene.bind("CitySample", "Ground")
```

3. Merkez araç başlangıç konumudur. Kara için düz ve açık 90 × 90 m, deniz için 96 × 96 m alan ayırın. Kıyı örneği için ayrıca su yüzeyi gerekir. Hava merkezinin altında en az 15 m boşluk bırakın. Bot rotaları sabit, arazi takibi ve bina çarpışması henüz yok.
4. İsteğe bağlı GC.Alert etiketli Target Point konumlarında kampanya sırasında kırmızı ışık belirir. GC.ConflictFX etiketli, Actor Hidden In Game açık ve çarpışması kapalı dekor aktörleri yalnızca kampanya girişinde görünür olur. Duman, enkaz ve benzeri içerikleri sahneye ayrıca ekleyin.
5. Kaydedip Play ile deneyin. Skor panelinde profil adını kontrol edin. İşaretsiz modlar eski test alanını kullanır. Sistem sadece açık seviyeyi okur, harita indirme veya seviyeler arası geçiş yapmaz. Prototip görev kapıları ve işaretleri hazır sahnede yeniden yerleştirilmelidir.
