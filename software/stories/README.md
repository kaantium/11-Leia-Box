## 🎭 Figür – Hikâye Eşleştirme Tablosu (Figure Playlist)

Her RFID figürü, kendine ait bir hikâye klasörü ve bölüm sayısı ile eşleştirilmiştir.  
Aşağıdaki yapı, figür okutulduğunda hangi klasörden kaç bölüm çalınacağını belirler:

```cpp
FigurePlaylist figurePlaylists[] = {
  { "56:F4:1C:06",          "Hacivat",              1, 3 }, // /01/001-003.mp3
  { "1D:4C:D3:E8:11:10:80", "Kirmizi Baslikli Kiz", 2, 3 }, // /02/001-003.mp3
  { "C7:DF:F3:05",          "Kopek",                3, 3 }, // /03/001-003.mp3
  { "1D:4B:D3:E8:11:10:80", "Pinokyo",              4, 3 }  // /04/001-003.mp3
};
