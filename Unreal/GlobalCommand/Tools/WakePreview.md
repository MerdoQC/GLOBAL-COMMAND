# Deniz arenası görsel önizlemesi

Unreal 5.9 Editor hedefini bu daldan derle. Editörde Python betiği çalıştırma menüsünden bu klasördeki BuildWake.py dosyasını bir kez çalıştır. WaterPlane paketindeki köpük dokusundan /Game/GlobalCommand/Water/M_GC_Wake oluşturulur. Var olan materyal korunur. Çıktı günlüğünde kullanılan dokuyu ve materyalin derleme sonucunu kontrol et. Betiği çalıştırdıktan sonra deniz arenasına yeniden gir. Materyal yoksa iz kapalı kalır. Paketli sürüm için oluşturulan materyal ve bağımlılıkları cook listesine eklenmelidir.

## Görsel kontrol

Map_CoastalLandscape içinde takip ve üst kamerada aynı rotayı kontrol et. Sabitken köpük olmamalı. Dönüşte önceki iz su üzerinde kalmalı. Tam duruştan dört saniye sonra iz görünmemeli. Geri geçişte gövde üzerinden çizgi geçmemeli. Ufka yakın açıda yüzeyin üstünde yüzen şerit, titreşim veya gri dama görünürse önizlemeyi birleştirme. Desert_H üzerinde eski küre efektinin kaybolduğunu kontrol et.

## İncelenen kaynaklar

- Bridge Command, src/Water.cpp, src/MovingWater.cpp, src/OwnShip.cpp ve bin/shaders/Water_ps.glsl. Dünya konumunda örnekleme ve filtrelenmiş hareket esas alındı. Global Command kendi dalga fonksiyonunu kullanıyor. Su materyalinin gerçek GPU yüksekliği okunmuyor.
- LOTUSim-Unity-modules altındaki custom-hdrp bağımlılığı, Runtime/Water/WaterSurface.cs. Köpük maskesi ve kalıcılığı ayrı tutuldu.
- Kullanıcının Danger from the Deep pre3327 paketindeki foam.png ve foamamounttrail.png ile under_water.fshader incelendi. Doku ile iz yoğunluğunun ayrı ele alınması referans oldu. Su altı shader'ı bu değişikliğe dahil edilmedi.

Referans projelerin dosyaları dağıtılmıyor. Grafik doğrulaması için Unreal Editor gereklidir.
