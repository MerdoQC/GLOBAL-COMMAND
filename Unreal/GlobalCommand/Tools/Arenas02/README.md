# Global Command • Arena 02

UE 5.9 GlobalCommand projesinde önce açık çalışmalarını kaydet. Python eklentisi açıkken Execute Python Script üzerinden CreateArenas.py çalıştır. Betik FBX dosyalarını kendi klasöründe arar. Dört ayrı harita oluşturur ve mevcut haritaları atlar. Content/GCPreview02 içinde GC_Air, GC_Infantry, GC_Tank ve GC_Sea sahnelerini aç. TR ve GR tasarımları kurgusaldır. Arenas02.jpg Blender önizlemesidir.

Bu bir statik ölçek ve görünüm denemesidir. Deniz düz yüzeydir. FBX dosyalarında gömülü renk dokuları vardır. Hareket, animasyon, oynanış bağlantısı ve ayrıntılı çarpışma yoktur. Blender 4.3 ile yeniden üretmek için boş bir çalışma klasöründe blender -b -P build.py çalıştır. render.py dört sahneyi FBX dosyalarından oluşturur.

GitHub kaynaklarından üretmek için önce Blender 4.3 ile build.py çalıştır. ZIP içinde FBX dosyaları hazırdır. render.py yakın planları, overview.py genel planları üretir. Cycles ışığı ve gökyüzü Unreal'a aktarılmaz. Ülke renkleri kurgusaldır.
