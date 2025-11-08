#include "Arduino.h"
#include "DFRobotDFPlayerMini.h"

HardwareSerial mySerial(2); // UART2 kullanıyoruz (GPIO16=RX2, GPIO17=TX2)
DFRobotDFPlayerMini player;

int currentTrack = 1;  // Başlangıç parça numarası
const int totalTracks = 4;  // SD karttaki toplam parça sayısı

void setup() {
  Serial.begin(115200);
  mySerial.begin(9600, SERIAL_8N1, 16, 17); // RX=16, TX=17
  Serial.println("DFPlayer başlatılıyor...");

  if (!player.begin(mySerial)) {
    Serial.println("❌ DFPlayer bulunamadı!");
    while (true);
  }

  Serial.println("✅ DFPlayer başarıyla başlatıldı!");
  player.volume(15);  // 0-30 arası ses seviyesi
  delay(500);

  Serial.print("Başlıyor: ");
  Serial.println(currentTrack);
  player.play(currentTrack);
}

void loop() {
  // DFPlayer'dan gelen olayları dinle
  if (player.available()) {
    uint8_t type = player.readType();
    int value = player.read();

    // Parça bittiğinde otomatik sıradaki parçaya geç
    if (type == DFPlayerPlayFinished) {
      Serial.print("Bitti: ");
      Serial.println(value);

      currentTrack++;
      if (currentTrack > totalTracks) currentTrack = 1;  // Baştan başla

      Serial.print("Sıradaki parça: ");
      Serial.println(currentTrack);
      player.play(currentTrack);
    }
  }
}
