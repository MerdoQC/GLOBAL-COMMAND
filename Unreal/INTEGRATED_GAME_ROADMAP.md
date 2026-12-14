# GLOBAL COMMAND — Birleştirilmiş geliştirme kararları
Tarih: 2026-12-14

## Ana proje
- Unreal/GlobalCommand/GlobalCommand.uproject, UE 5.9; develop/strategy-core.
- Mevcut C++ Slate ülke yönetimi, ekonomi, ticaret, finans, diplomasi ve haberler korunur.
- Eski HTML prototipi referans; ikinci bir uygulama ve ikinci kayıt sistemi oluşturulmaz.
- Diğer sohbetten V0.1 ZIP henüz incelenmedi; içeriği doğrulanmadan mevcut proje üzerine yazılmaz.
- Gerçek ülke isimleri sivil yönetim katmanında; oynanabilir çatışmalar kurgusal taraflar, haritalar, araç özellikleri ve oyun kurallarıyla bağımsızdır.

## Oyun modları
Air, Tank, Naval, Infantry, Random. II. Dünya Savaşı esintili ortak kurgusal sahil bölgesi. İlk hedef offline 4v4, 1 oyuncu + 7 bot; çevrimiçi daha sonra. Arena antrenmanı kalıcı ülke kaynağı veya envanter değişikliğine neden olmaz. Ayrı kurgusal kampanya senaryolarında oyun sonucu yalnızca kurgusal kampanya kayıtlarına yansır. Ortak görev kimliği, tekil sonuç işleme, iptal ve geri dönüş akışı tasarlanır. Gerçek ülkelere ait operasyon verileri kullanılmaz.

## Görsel varlıklar
- Mevcut Fab adayları: Coastal Landscape, Water Planes, Realistic Desert Pack, Neon Parallax (kullanıcı indirdi; doğru projeye aktarım doğrulanmadı).
- OpenTop CC0 olarak işaretlenen çevre varlıkları, Frontline uygun lisanslı bitkiler, OceanResearch deniz ortamı: dosya bazında lisans ve teknik kontrol bekliyor.
- Panzer War eski sürüm: kod ve içerik lisansları ayrı doğrulanmadan aktarılmaz.
- Diğer sohbet adayları: Spring 1944, Linux Air Combat, SkyArena, Warzone 2100, Zero-K, 0 A.D., BZFlag, Realtime Tanks, Corsairs, Danger from the Deep, Chiip, Frag Protocol. Henüz kabul edilmiş varlık değildir.
- Ticari oyunlar görsel referans; dosyaları kopyalanmaz. MIT/BSD/Apache/CC0 öncelikli; Unreal lisansıyla uyumsuz içerik dahil edilmez. Her varlık için kaynak, sürüm, yazar, lisans, atıf, değişiklik ve import yolu kaydedilir.
- Ek içerik bütçesi varsayılan 0 TL; satın alma ancak kullanıcı onayıyla.
- Yüksek kaliteli grafik hedeflenir; düşük/orta/yüksek/ultra profilleri ve çözünürlük ölçeği, LOD; arayüz kalitesi bağımsızdır.

## Uygulama sırası (öneri)
1. Mevcut geliştirme dalı derleme ve kayıt regresyonu; gerçek proje yolu tespiti; ikinci ZIP denetimi.
2. Ortak görsel tema, 2 sütunlu ülke profili, menü ve haber/finans okunabilirliği.
3. Ortak kurgusal sahil haritası: yükseklik, su, bitki, ışık, hava koşulları, liman, köy. Ayrı harita katmanları/level instance; gerekli eklentiler test edilerek etkinleştirilir.
4. Tek araçla hava arena kontrolü ve kamera; ardından kara, deniz ve piyade.
5. Ortak 4v4 maç akışı ve botlar, sonuç ekranı, Random; önce bir modda uçtan uca doğrulama.
6. Kurgusal kampanya görev bağlantısı ve kayıt bütünlüğü; gerçek ülke sivil ekonomisinden ayrım.
7. Online multiplayer, performans profilleri ve Windows paketleme.

## Kabul ölçütleri
- Gerçek UE ekran görüntüsüyle grafik doğrulama; konsept görseller teslim edilmiş oyun sayılmaz.
- Windows UE derleme ve otomasyon testleri; mevcut kayıt dosyalarının geriye uyumluluğu.
- Harita geçişi, çıkış, duraklatma, tekrar maç; aktör ve UI temizliği.
- Ücretsiz arena sonuçları sivil kampanya kayıtlarını değiştirmez.
- Yedi bot ve oyuncu kadrosu; maç skoru ve sonuç ekranı tutarlı.
- Lisans kayıtları ve paketleme kontrolü.

Bu belge tasarım ve kabul planıdır, uygulanmış özellik veya başarılı derleme beyanı değildir.
