# Hazır sahneler

## Kıyı haritası

Map_CoastalLandscape açıkken deniz yüzeyinde en az 100 × 100 m engelsiz bir bölgenin ortasına tek bir Target Point yerleştirin. Actor Tags alanına `GC.Coastal.Sea` ekleyin. Noktanın Z değeri teknenin başlangıç yüksekliğidir. Ayrı hava işareti yoksa uçuş başlangıcı aynı X/Y konumunda suyun ve 25 örnekte görülen en yüksek yüzeyin 60 m üzerinde hesaplanır. Yüksekliği ayrıca ayarlamak için başka bir noktaya `GC.Coastal.Air` ekleyin. Arazi taraması sadece başlangıç içindir ve rota boyunca çarpışma kontrolü sağlamaz. Ek bir su düzlemi eklemeden önce haritanın kendi deniz yüzeyini kontrol edin.

## Çöl haritası

İlk test için RealisticDesertPack/Maps/Desert_H kullanılacak. Kaynak projenin Content Browser panelinde yalnızca Desert_H seviyesini seçin. Asset Actions → Migrate ile tüm bağımlılıklarını GlobalCommand projesinin Content klasörüne aktarın. Hedefte Desert_H seviyesini açıp GCommandMode ile Play başlatın. MertV1 başlangıç haritası değişmez.

Desert_H açıkken hava ve kara modları önce özel işaretlere bakar. İşaret yoksa arazi üzerinde 25 aday alanı tarar. Uygun zemin bulunamazsa skor çubuğunda Test alanı görünür. Bu durumda aşağıdaki elle yerleştirme adımlarını kullanın. Paket içeriği ve bağımlılıklarını GitHub'a eklemeyin.

Paket içerikleri depoya dahil değildir. Epic/Fab hesabından edinilen örnek projelerin kopyalarında çalışın. Sürüm ve eklentileri doğrulayın. Kullanacağınız içeriği bağımlılıklarıyla taşıyın. Örnek projelerin oyun kodunu veya GameMode ayarını aynen taşımayın. Fab kaynak dosyalarını herkese açık depoya koymayın.

| Paket | Harita içindeki Target Point için Actor Tags |
|---|---|
| Desert_H | GC.Desert_H.Ground veya GC.Desert_H.Air |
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

3. Kara başlangıcını zeminden 65 cm yukarı koyun. Oyuncu aracı Visibility kanalında zemini izler. Test için 90 × 90 m açık arazi seçin. Botlar sabit rotada çalışır. Deniz için 96 × 96 m su alanı ayırın. Coastal yalnızca arazi içerir. Hava başlangıcının altında en az 15 m boşluk bırakın. Bina çarpışması ve botların araziye uyumu henüz yok.
4. Dekor olarak kullanılacak hazır enkazları ve terk edilmiş araçları sahneye yerleştirin. Yalnızca ilgili Static Mesh Actor nesnelerini seçip `ready_scene.static_decor()` çalıştırın. Tüm maç boyunca görünür kalırlar. Önceki GC.Alert ve GC.ConflictFX etiketleri oyun sırasında işlenmez. Paket kendi hava durumu sistemini içeriyorsa ayrıca sabit bir ön ayar seçin.
5. Content Browser içinde yerel araç modelini seçin. Ön yön +X, yukarı +Z olmalı. Örneğin `ready_scene.bind_vehicle("Terra_T60")` modeli mevcut araç yoluna kopyalar. Var olan dosyaların üzerine yazmaz. Slotlar Aero_A100, Aero_A200, Terra_T60, Terra_T80, Maris_M40 ve Maris_M70. Malzeme bağımlılıklarını koruyun.
6. `ready_scene.report()` ile açık seviyedeki başlangıç noktalarını ve altı araç yolunu kontrol edin. Kaydedip Play ile deneyin. İşaretsiz modlar eski test alanını kullanır. Harita indirme, otomatik seviye geçişi ve hazır sahnelerde görev kapılarını yeniden yerleştirme yoktur.
