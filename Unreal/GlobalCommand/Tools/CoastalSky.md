# Global Command • Gün batımı

Unreal 5.9 C++ Editor hedefini derle. Map_CoastalLandscape haritasını aç ve mevcut çalışmalarını kaydet. Perspektif görünümünü deniz üzerinde, çevrede en az 50 metre açık alan ve aşağıda en az 30 metre boşluk olan bir noktaya getir. Mevcut GC.Coastal.Air işareti varsa önceliklidir. Execute Python Script ile CoastalSky.py çalıştır. Betik GC_SunsetCoast kopyasını ve M_WingMist materyalini Content/GCFlight altında oluşturur. Mevcut kopyanın üzerine yazmaz.

Output Log uyarılarını incele. Bulut materyali atanmamışsa VolumetricCloud için bir Volume materyali seç. Güneş kıyının arkasında kalırsa Directional Light açısını sahneye göre değiştir. Intel Arc için gerekirse Volumetric Fog kapatılabilir.

GC_SunsetCoast açıkken Play ile hava arenasına gir. Sağ fare ile etrafa bak, C ile kamera değiştir. Kanat izi kokpitte kaybolmalı ve arena kenarında haritayı kesmemeli. Oyuncu ile çevredeki yedi uçak mevcut modelleri kullanır. GC Shadow ayrıca yüklenmez. Prosedürel izler Niagara varlığı gerektirmez. Paketli sürümde /Game/GCFlight klasörünü cook listesine ekle.
