# Hava arenasi: web prototipinin uyarlanmasi

Durum: tasarim ve veri hazir; C++ tarafi DERLENMEDI ve bu dalda degistirilmedi.

## Web prototipinden Unreal hava arenasina tasinacaklar
1. Zorluk (DIFFS): dusman donus hizi, takip kazanci, onden hedefleme (lead), ates menzili/hizalama/saçilma, hasar, dalga sayisi (3/4/5), dalga basi can/fuze, saldiriyi birakip acilma. Degerler `Prototypes/AirArenaWeb/src/babylon.html`.
2. Gorev akisi: dalga temizleme -> "gemiye don" -> acili pistte inis (tel yakalama) -> yeniden donanim.
3. Komuta Merkezi ulke secimi: bayrakli liste, ulke dosyasi (endeks cubuklari, bolge/dunya karsilastirmasi), secim animasyonu.

## Bayraklar (Slate)
`Content/Flags/<KOD>.png` (128x96, kodlar GCivilStrategy ile ayni, ayrica EMU/AIA/CBF/PIC/AET). Onerilen yukleme: `FSlateImageBrush(FPaths::ProjectContentDir()/TEXT("Flags/")+Code+TEXT(".png"), FVector2D(42,31))` ve `RefreshCountryList()` icindeki satir dugmesine `SNew(SImage)`; uasset ice aktarma gerekmez. `.png` icin LFS kurali yok.

## Komuta Merkezi'nden baslatma
`FPlatformProcess::LaunchURL` ile `index.html?country=<SelectedCode>&diff=<d>&plane=<p>&autostart=1`. Arena sonucu sivil kampanyayi degistirmez (INTEGRATED_GAME_ROADMAP.md).
