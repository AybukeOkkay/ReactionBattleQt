# Reaction Battle Arena (Qt)

2 oyunculu refleks oyunu.
Oyuncular `A` ve `L` tuslariyla yarisir. Geri sayim, ozel x2 raund, zorluk seviyesi, skor/streak takibi ve match modu icerir.

## Ozellikler

- 2 oyunculu reaksiyon oyunu (`P1: A`, `P2: L`)
- Geri sayim (`3-2-1`)
- Rastgele ozel raund (x2 puan)
- Zorluk seviyeleri (Easy / Normal / Hard)
- Match mode: Serbest Mod, Best of 3/5/9
- Streak, false start, en iyi sure takibi
- Kisa ses efektleri (beep)
- Raund sonu popup animasyonu
- Son olaylar paneli (mac gecmisi)

## Kisayollar

- `R`: Raund baslat
- `Esc`: Maci sifirla

## Gereksinimler

- Qt 6 (Widgets)
- CMake >= 3.16
- C++17 derleyici

## Derleme

```bash
cmake -S . -B build
cmake --build build
```

## Calistirma

Derleme sonrasi olusan `ReactionBattleQt` calistirilabilir dosyasini calistirin.

## Proje Yapisi

- `main.cpp` - Uygulama giris noktasi
- `mainwindow.h` - Ana pencere sinifi
- `mainwindow.cpp` - Oyun mantigi ve arayuz
- `CMakeLists.txt` - Derleme yapilandirmasi
- `.gitignore` - Git ignore kurallari
