# Araç yönleri ve hareket

Bridge Command içindeki src/OwnShip.cpp dosyasında AngleCorrection ile model yönü düzeltiliyor. Dönüş hızı zamanla bütünleştirilerek baş açısı güncelleniyor. Global Command gemilerinde mevcut hız sınırları korundu ve açısal hızın hedefe yumuşak geçişi eklendi. Tepki katsayısı oyun için seçildi. Tam hidrodinamik benzetim yapılmıyor.

LOTUSim systems/render_interface/src/render_plugin.cpp ve tcpudp_messages.cpp konum ve dönüşü birlikte iletiyor. Global Command uçuşunda tek bir hareket adımı hem görünüm hem konum için kullanılıyor. Mevcut arcade uçuş modeli korunuyor.

## Model yönü

Eski V ayarı varsa önceliklidir. Modelde GC_Nose adlı bir Static Mesh socket varsa merkezden bu noktaya yön, yerel ileri eksen kabul edilir. Yoksa Unreal Editor içinde hava ve deniz modellerinin uzun eksenindeki iki uç karşılaştırılır. Daha dar uç bir tahmindir. Kara modellerinde uzun eksen kullanılır. Simetrik modellerde, geniş kanatlarda veya CPU verisi olmayan paketli sürümlerde model başına GC_Nose kullanılması önerilir. V ile yapılan yeni ayarlar otomatik yön üzerine eklenir.

## Doğrulama

Unreal Automation penceresinde GlobalCommand.Arena.VisualMotion ve GlobalCommand.Arena.FlightMotion çalıştırılır. Üç uçak için takip kamerasında düz uçuş, sağ ve sol dönüş, irtifa sınırı ve arena geçişi kontrol edilir. Deniz ve kara araçlarıyla sınıra çapraz yaklaşılır. Durduğunda aracın sınır boyunca kaymaması ve geri çıkabilmesi gerekir. Görsel doğrulama için yerel Exhibition varlıkları gereklidir.
