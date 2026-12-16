# GLOBAL COMMAND – Teknik İnceleme (preview/sunset-flight, commit 06df389)

Kapsam: `Unreal/GlobalCommand` altındaki C++ (~8.500 satır), config, Python/Blender araçları ve ScenarioArt modelleri.
Yöntem: kaynak okuma, statik kontroller, Blender (bpy 5.3) ile modellerin sayısal ve görsel incelenmesi.

**Önemli sınır:** Bu ortamda Unreal Engine yok. C++ derlenmedi, oyun çalıştırılmadı, fizik test edilmedi.
Aşağıdaki "doğrulandı" ibareleri yalnızca kodu/dosyayı okuyarak veya Blender'da ölçerek doğrulanan şeyler içindir.

## 1. Özet

| Alan | Durum |
|---|---|
| Derleme | Statik kontrolde sorun yok (header/cpp uyumu, parantez dengesi, include-modül eşleşmesi). Motor API'sine karşı doğrulanmamış çağrılar var, aşağıda. Gerçek derleme UE içinde yapılmalı. |
| Model bağlantısı | Repoda `Content/Vehicles` yok, ancak geliştiricinin yerel makinesinde var (Git'e eklenmemiş). Yeni ScenarioArt modelleri (GC_Shadow, GC_543, GC_Dune, GC_Street) henüz katalog sistemine bağlı değil. |
| Performans | Config Arc 140V için mantıklı bir temele sahip ama Nanite kapalıydı; 138 bin / 632 bin üçgenlik modeller Nanite'sız ağır. |
| Mimari | Tek dev sınıf, veri C++ içine gömülü, hazır UE sistemleri az kullanılmış. |

## 2. Doğrulanan bulgular

### 2.1 Araç asset'leri repoda yok, yerelde var (düzeltilmiş bulgu)
- `GVehicleVisual.h` ve `GDisplayHangar.cpp`, araç görselini `/Game/Vehicles/<Ad>/SM_<Ad>` (ve `/Game/Exhibition/...`) yolundan yükler (`Aero_A100/A200`, `Terra_T60/T80`, `Maris_M40/M70`).
- Bu klasörler **commit edilmiş repoda yok**. İlk incelemede yalnızca repoya baktığım için "araçlar Blender modeline bağlı değil" sonucuna varmıştım; bu yanlıştı. Geliştiricinin yerelinde `Content/Vehicles` (6 Blender modeli), `Content/Exhibition` ve `Content/Audio` mevcut, ama `git status` bunları takip edilmeyen (`??`) gösteriyor.
- Sonuç: repoyu temiz klonlayan biri (veya CI) küre ve küp yedek görselini görür. Bu klasörlerin ya LFS ile commit edilmesi ya da bilinçli olarak dışarıda tutuluyorsa kurulum belgesine yazılması gerekir.
- Asset bulunamayınca kod sessiz kalıyordu; artık Output Log'a bir kez uyarı yazıyor.
- Yeni ScenarioArt modelleri (`GC_Shadow`, `GC_543`, `GC_Dune`, `GC_Street`) henüz `Content/Vehicles` veya hangar kataloğuna bağlı değil. İçe aktarma betiği bunları `/Game/GlobalCommand/Models/` altına koyar ve mevcut asset'lerin üzerine yazmaz.

### 2.2 Modeller (sayılarla)
| Model | Üçgen | Vertex (orijinal → temizlenmiş) | Materyal / doku | Not |
|---|---|---|---|---|
| GC_Shadow (jet) | 10.468 | 17.333 → 5.476 | 9 / doku yok | Düz renkli materyaller, UV var |
| GC_543 (gemi) | 16.720 | 28.839 → 9.777 | 9 / doku yok | Doku yok |
| GC_Dune (tank) | 137.948 | 269.892 → 70.872 | 8 / 1 doku | LOD yok; jete göre yaklaşık 13 kat üçgen |
| GC_Street (çevre) | 632.860 | 350.488 → 347.191 | 2 / doku yok | Modifier'lar sonrası; ham blend 261 bin üçgen |

- Export `mesh_smooth_type='FACE'` ile yapılmış; tank blend'inde 0/123.368 poligon smooth. Welding ile yaklaşık 3-4 kat vertex azalması **ölçüldü**. Görsel fark yan yana render'da küçük çıktı; kazanç esas olarak bellek/vertex maliyetinde ve temiz normallerde.
- 8 (jet) ve 16 (tank) sıfır alanlı üçgen vardı, temizlendi.
- Jet ve gemi PBR dokusuz (yalnızca düz renk). "Gerçekçi grafik" hedefi için bu en büyük görsel açık: normal/roughness/metallic doku, panel çizgileri, kir/aşınma yok.
- Gemi `.blend` içinde 494 bin üçgen `Swell`/`Wake` sahne geometrisi var; export'a girmiyor, iyi.

### 2.3 Fizik ve hareket (`GNativeDrive.cpp`)
Kod okunarak çıkarılan tasarım gözlemleri (test edilmedi):
- Chaos'tan yalnızca çekirdek yapılar kullanılıyor (`FAerofoil`, `FSimpleSuspensionSim`) ve tek bir kutu gövde üzerinde elle kuvvet uygulanıyor. `ChaosVehicleMovementComponent`/Modular Vehicles kullanılmıyor. Dokümanda bu bilinçli bir tercih olarak yazılmış.
- Açısal hız her kare `SetPhysicsAngularVelocityInDegrees` ile ezilip hedef yönelime zorlanıyor. Bu pratikte yarı-kinematik dönüş; çarpışma ve süspansiyondan gelen tork etkisini bastırır. "Arcade" için kabul edilebilir, "Chaos tabanlı gerçekçi fizik" değil.
- Kuvvetler oyun thread'inde `Tick`'te, değişken `Dt` ile (0.0001-0.05) uygulanıyor. Chaos sabit adımla çalıştığından, kare hızı düştüğünde (Arc 140V'de olası) davranış değişebilir. Async physics veya `FCalculateCustomPhysics` ile sabit adımda uygulamak daha kararlıdır.
- Zemin aracı, gövde Z'si arazi taramasından 85 cm uzaklaşınca (`GNativeDrive.cpp:238`) kalıcı olarak "arcade" moda düşüyor. Eğimli arazide hızla yedek moda düşme riski var.
- Deniz modu su çakışması bulamazsa yedek moda düşüyor. Dokümandaki `WaterBodyCollision` / overlap uyarısı doğru bir risk.
- `gc.NativeDrive` varsayılan 1 (Chaos önizleme). Test edilmeden varsayılan açık.

### 2.4 Motor API riskleri (derlemede ilk bakılacaklar)
Bunlar yanlış olduğu kanıtlanmış değil, yalnızca bu ortamda doğrulanamadı:
- `Chaos::FAerofoilConfig` alanları `MinCeiling`/`MaxCeiling` (`GNativeDrive.cpp:276-277`). Bu alan adlarının 5.9'daki yapıda olduğunu kontrol edin.
- `FSimpleSuspensionConfig::SetSuspensionMaxRaise/Drop`, `FAerofoil::SetDensityOfMedium/SetControlSurface`.
- `UBuoyancyComponent` pontoon alanları (`BuoyancyData.Pontoons[].Radius/RelativeLocation`).
- `r.Nanite`, `r.Substrate` gibi config anahtarlarının 5.9'daki adları.

### 2.5 Mimari
- `GCommandController.cpp` 2.155 satır: kampanya, UI, arena, sandbox, haber, ticaret, kayıt hepsi tek `APlayerController`'da, arayüz Slate ile C++ içinde.
- Ülke/sınır verisi C++ içinde gömülü (`GCivilStrategy.cpp` ~200 ülke kodu satırı, `GCivilBorders.inl` 287). Data Table/Data Asset yok, tasarımcı veriyi editörden değiştiremez.
- Kayıt, el yazması `FMemoryWriter` serileştirmesi; `USaveGame`/slot sistemi yok.
- "4v4 arena": kodda görünen 7 bot, `SetDemoRoute` ile dairesel rota izleyen araçlar. Gerçek bot AI/savaş yok (State Tree, Behavior Tree, EQS kullanılmıyor).
- Faydalı olan: header/cpp uyumlu, `EndPlay` temizliği düzgün, saf-matematik katmanları (`GFlightMotion`, `GDriveAssist`) ayrı ve 11 otomatik testle kapsanmış.
- Niagara efektleri (`NS_Air`, `NS_Dust`, `NS_Spray`) kodda isteğe bağlı aranıyor ama repoda yok.

## 3. Altı soruya kısa cevap

1. **Derleme/mimari:** Statik hata bulunmadı. Risk 2.4'teki API'lerde ve tek-dev-sınıf mimarisinde.
2. **Model kalitesi:** Jet/gemi için geometri yeterli prototip düzeyi, doku yok. Tank gereksiz yoğun. Yeni modeller henüz kataloğa bağlı değil (2.1).
3. **Hareket/fizik:** Çalışan bir yarı-kinematik arcade sistem; "Chaos tabanlı gerçekçi" değil. Test edilmeden varsayılan açık.
4. **Hazır kütüphaneler:** Kullanılan: Chaos çekirdek, Water, Niagara, Enhanced Input, Spring Arm. Kullanılmayan ve değerlendirilmesi gerekenler: Data Table/Data Asset, `USaveGame`, Game Instance/World Subsystem, State Tree (bot AI), UMG/Common UI, Mover plugin (5.9'daki durumunu kontrol edin), MetaSounds, Niagara ribbon (kanat izi şu an `ProceduralMeshComponent` ile ~20 Hz yeniden kuruluyor).
5. **Arc 140V + 32 GB:** Aşağıda.
6. **Ticari kalite için eksikler:** Aşağıda yol haritası.

## 4. Arc 140V için performans notları
Arc 140V entegre GPU'dur ve sistem belleğini paylaşır; 32 GB RAM bunun için avantajdır ama bant genişliği sınırlıdır.
- **Yapıldı:** `r.Nanite.ProjectEnabled=True` (tank ve sokak modelleri için), `r.MSAACount=1` (deferred+TSR'de MSAA işe yaramaz), `r.Streaming.PoolSize=3072` ve `LimitPoolSizeToVRAM=0` (entegre GPU'da havuzun küçük bulunmasını önler), dinamik çözünürlük açık, `DefaultScalability.ini` ile 4 kalite kademesi.
- **Olduğu gibi bırakıldı:** Lumen/GI kapalı, VSM kapalı, `ScreenPercentage 75` + TSR. Bunlar entegre GPU için doğru başlangıç.
- **Ölçülmeli:** `r.Substrate=True` (piksel başına 80 bayt) entegre GPU'da pahalı olabilir; kullanılmıyorsa kapatmayı deneyin. XeSS eklentisi TSR'ye alternatif olabilir. `r.GenerateMeshDistanceFields` Lumen/DF gölge kullanılmıyorsa kapatılabilir (derleme süresi ve bellek).
- Nanite'ı mesh bazında açın (Street, Dune); jet ve gemide LOD zinciri kullanın.

## 5. Yapılan değişiklikler
| Dosya | Değişiklik |
|---|---|
| `Config/DefaultEngine.ini` | Nanite açık, MSAA 1, streaming havuzu, Nanite kenar eşiği |
| `Config/DefaultGameUserSettings.ini` | Dinamik çözünürlük açık |
| `Config/DefaultScalability.ini` | Yeni: gölge/görüş mesafesi/efekt kademeleri |
| `Source/GlobalCommand/GVehicleVisual.h` | Asset yoksa bir kez uyarı logu |
| `Tools/ScenarioArt/OptimizeForUE.py` | Yeni: weld, dejenere temizliği, smooth-by-angle, FBX export (çalıştırıldı, doğrulandı) |
| `Tools/ScenarioArt/ImportScenarioArt.py` | Yeni: FBX'leri `/Game/GlobalCommand/Models/` altına, Nanite/LOD/collision ayarlarıyla içe aktarır; varsayılan olarak üzerine yazmaz (**UE'de çalıştırılmadı**) |
| `Tools/ScenarioArt/Optimized/*.fbx` | Üretilmiş çıktılar |

## 6. Önerilen sıra
1. UE'de derle (`Tools/Test-NativeDrive.ps1`), hataları düzelt.
2. `ImportScenarioArt.py` ile yeni modelleri `/Game/GlobalCommand/Models/` altına aktar, log'u oku; sonra katalog bağlantısını ayrıca planla.
2b. `Content/Vehicles`, `Exhibition` ve `Audio` klasörlerini LFS ile commit et veya bilinçli dışarıda tutuluyorsa belgele.
3. Arena'da `gc.NativeDrive 0/1` ile karşılaştır; `stat unit` ve `stat gpu` ile Arc 140V ölçümü al.
4. Jet/gemi/tank için PBR doku (Substance veya Blender bake), panel normal haritaları.
5. Veriyi Data Table'a taşı, `GCommandController`'ı bölmek için ilk adım olarak ülke/ekonomi verisini ayır.
6. Bot AI için State Tree; kanat izi için Niagara ribbon.
7. Fab çevre paketlerini (6 GB) tek bir test haritasında Nanite ayarlarıyla ölç.
