# UE 5.9 fizik denemesi

Editörü kapatıp bu klasörde PowerShell üzerinden .\Test-NativeDrive.ps1 çalıştır. Farklı kurulum için -UE ile UE_5.9 klasörünü belirt. Betik proje modülünü derler ve GlobalCommand.Arena testlerini çalıştırır. Bu testler oynanışın veya görsellerin doğrulandığı anlamına gelmez.

## Editör kontrolü

1. Output Log açıkken oyuncu olarak arenaya gir. “GC native drive active” fizik gövdesinin çalıştığını, “using arcade drive” yedek modun seçildiğini gösterir. Bot ve sergi modelleri eski rotalarında kalır.
2. Uçuşta W ve S ile hızı, A ve D ile dönüşü, yukarı ve aşağı oklarla eğimi kontrol et. C ile kamera değiştir. Takip kamerası engelde yaklaşmalı. R ile yeniden başlattığında önceki hız ve fizik gövdesi kalmamalı.
3. Desert_H üzerinde eğimli zeminde dört süspansiyon noktasını dene. Basit test alanında eski sürüş korunur. Araç tek fizik gövdesine sahiptir. Bağımsız tekerlek veya palet iskeleti gerekmez. Tekerlek kemiği animasyonu yapılmaz.
4. Water Body Ocean ile su çakışması varsa dört ponton devreye girer. WaterPlane materyali tek başına Water Body değildir. WaterBodyCollision profili ve PhysicsBody overlap ayarını kontrol et. Su desteği kaybolursa arena yeniden açılana kadar eski yüzdürme kullanılır.
5. Eski hareketle karşılaştırmak için arenadan çık, konsolda gc.NativeDrive 0 gir ve yeniden aç. Geri dönmek için gc.NativeDrive 1 kullan. Kamera ve giriş sistemi her iki modda da ortaktır.

## Entegrasyon kapsamı

Chaos Vehicles Core kanat kuvveti ve dört yay hesabını sağlar. Uçuşta itki bileşeni ve yön desteği kullanılır. Yerçekimi uçuşta kapalıdır. Sayısal değerler kurgu oyun ölçeğinde başlangıç ayarlarıdır. Kara sürüşü destekli hız kontrolü kullanır. Chaos Modular Vehicle veya tam aktarma organı simülasyonu yoktur.

İsteğe bağlı Niagara sistemleri /Game/GlobalCommand/FX altında NS_Air, NS_Dust ve NS_Spray adlarıyla aranır. User.Speed 0–1 aralığındadır. Bu varlıklar dağıtıma dahil değildir. Bulunmazlarsa efekt üretilmez. Önceki köpük materyali için WakePreview.md geçerlidir.
