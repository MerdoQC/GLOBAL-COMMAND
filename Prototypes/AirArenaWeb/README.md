# Air Arena Web (Babylon.js hava arenasi prototipi)

Tarayicida calisan hava savasi prototipi. Unreal hava arenasinin (GAirCombat) oynanis kurallarini hizli denemek icin kullanilir.
Calistirma: `Oyna.bat` (yerel sunucu) veya `index.html` yerel sunucudan.

## Akis
Komuta Merkezi (ulke secimi, bayrak, endeks cubuklari) -> Arena kurulumu (ucak, zorluk) -> savas (4-5 dalga) -> gemiye donus ve inis.

## URL parametreleri (Komuta Merkezi'nden baslatmak icin)
`index.html?country=TR&diff=normal&plane=f15&autostart=1`
- `country`: GCivilStrategy ulke/varlik kodu (TR, DE, EMU, AET ...). Verilirse ulke ekrani atlanir.
- `diff`: easy | normal | hard. `plane`: f35 | f15 | f15ex | j15t. `autostart=1`: dogrudan baslar.

## Veri
- `cc_data.js`: 176 yonetim birimi + Aetheria. Alanlar GCivilStrategy.cpp'deki `Countries()`/`Coalitions()` ve `CreateCampaign()` formullerinden uretildi (tools/entities.json). Degerler kurgusal oyun degerleridir.
- Bayraklar: flag-icons (MIT). EMU/AIA/CBF/PIC/AET icin ozgun, kurgusal bayraklar `tools/gen_special.py` ile uretildi. Kaynak SVG disinda PNG kopyalari `Unreal/GlobalCommand/Content/Flags/<KOD>.png` (128x96).
- Zorluk tablosu: `src/babylon.html` icinde `DIFFS` (kolay 3 dalga, orta 4, zor 5).

## Lisanslar / atiflar
Modeller CC-BY-4.0: F-15 (Muhamad Mirza Arrafi), F-15EX, J-15T, Christian II MBT (Jeyhun1985), Yuzhao (42manako). F-35 Meshy ile uretildi.
**Type 004 gemi modelinin yazari/lisansi dogrulanmadi; yayindan once kontrol edilmeli.** Bayraklar flag-icons (MIT), yazi tipleri Rajdhani/Orbitron/Share Tech Mono (SIL OFL): `licenses/`. Babylon.js Apache-2.0.

## Yeniden uretme
`tools/build.py` (yollar uretim makinesine gore ayarlanmistir), `tools/flags.mjs` (bayrak donusumu).
