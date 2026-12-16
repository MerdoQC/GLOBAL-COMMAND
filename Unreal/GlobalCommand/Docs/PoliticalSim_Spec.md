# Siyaset simülasyonu: kapsam ve tasarım (2026-12-16, kullanıcı isteklerinden)

Durum: TASARIM. Uygulanmadı, derlenmedi. Siyaset ekranı (Komuta Merkezi) ana ekrandır; hava savaşı onun içinden açılan bir bölümdür.
Veriler yalnızca herkese açık kaynaklardan alınır (gizli bilgi aranmaz); eksik/belirsiz değerler "tahmini" olarak işaretlenir.

## 1. Gerçek veri katmanı (JSON, kampanya başında okunur)
Ülke başına: GSYH, dış borç, iç borç, merkez bankası rezervi, vergi oranları, eğitim düzeyi, halk mutluluğu, nüfus. Her alan `{value, year, source, estimated}`.
Silah envanteri (açık kaynak sayılar): hava / deniz / kara alt sayfaları (örn. TR: F-16; ABD: F-22, F-35; saldırı helikopteri). Her satır `{type, count, year, source}`.
İkili ilişki matrisi: skor 0-100, kaynak bağlar (ittifak, ticaret, ambargo, tarihî gerginlik). Borç/alacak: dolar cinsinden `{borrower, lender, usd}`.

## 2. Ekranlar
- Ülke sayfası: Ekonomi (dış/iç borç, rezerv), Silahlar (hava/deniz/kara), İlişkiler (seçili oyuncu ülkesiyle %; o ülkenin en iyi 10 / en kötü 10 ülkesi), Borç (ben ona, o başkasına, benim ondan alacağım; USD).
- Haberler: akış ekranı, en önemli haberler üstte sabitli (pin), diğerleri ülke filtresiyle.
## 3. Ülkeler arası yapay zeka
Anlaşma, ambargo, ittifak tepkisi (örn. saldırı -> müttefik ambargosu), ultimatom, savaş ilanı oyun içi yapay zekâyla yürür; sonuçlar Haberler'e akar.
## 4. Haftalık güncelleme
Haftada bir dünya haberlerinden bozulan/yeni anlaşmalar JSON yaması olarak çıkarılır (zamanlanmış görev); oyun yamayı okuyup ilişkileri günceller.
## 5. Savaş ve hava savaşı bağlantısı
- Oyuncu savaş açabilir, kendisine savaş açılabilir, ultimatom verilebilir/alınabilir.
- Savaş süreli bir oturumdur. Takım ölüm/kill sayıları sonucu belirler. Savaş ortasında ateşkes teklif edilebilir; sonda ateşkes imzalanabilir.
- "Savaşa katıl": oyun baştan başlamaz; çatışmanın ortasına girilir, ölünce yeniden doğulur (respawn). Web prototipinde karşılığı: sürekli dalga + respawn modu.
## 6. Arena
Dalgalı eğitim uçuşları (web prototipindeki akış). Kampanya kayıtlarını değiştirmez. İleride çevrimiçi çok oyunculu.
## 7. Önerilen sıra
1) JSON şeması ve ekonomi+ilişki verisi, 2) ülke sayfası alt sayfaları, 3) Haberler ekranı, 4) tepki zinciri ve savaş/ultimatom/ateşkes, 5) hava savaşı entegrasyonu (respawn), 6) haftalık güncelleme görevi, 7) çok oyunculu.
