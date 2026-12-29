// Leitura do touch resistivo XPT2046 da CYD por software (bit-bang).
// Pinos da placa ESP32-2432S028: CLK 25, MOSI 32, MISO 39, CS 33, IRQ 36.
// Fazer por software deixa o SPI de hardware livre para o cartão microSD
// e permite ajustar a sensibilidade para dedinhos que apertam fraco.
#pragma once
#include <Arduino.h>

class ToqueXPT2046 {
 public:
  void iniciar() {
    pinMode(CS, OUTPUT);
    pinMode(CLK, OUTPUT);
    pinMode(MOSI, OUTPUT);
    pinMode(MISO, INPUT);
    pinMode(IRQ, INPUT);
    digitalWrite(CS, HIGH);
    digitalWrite(CLK, LOW);
  }

  // Retorna a pressão (0 = sem toque) e a posição bruta (0..4095)
  int ler(int& x, int& y) {
    digitalWrite(CS, LOW);
    int z1 = comando(0xB1);
    int z2 = comando(0xC1);
    int z = z1 + 4095 - z2;
    if (z1 < 10) z = 0;
    int xs[5], ys[5];
    for (int i = 0; i < 5; i++) {
      xs[i] = comando(0x91);
      ys[i] = comando(0xD1);
    }
    comando(0x90);  // desliga e reativa o IRQ
    digitalWrite(CS, HIGH);
    x = mediana(xs);
    y = mediana(ys);
    if (x < 50 || x > 4050 || y < 50 || y > 4050) return 0;
    return z < 0 ? 0 : z;
  }

 private:
  static constexpr int CLK = 25, MOSI = 32, MISO = 39, CS = 33, IRQ = 36;

  int comando(uint8_t cmd) {
    for (int i = 7; i >= 0; i--) {
      digitalWrite(MOSI, (cmd >> i) & 1);
      digitalWrite(CLK, HIGH);
      delayMicroseconds(1);
      digitalWrite(CLK, LOW);
      delayMicroseconds(1);
    }
    digitalWrite(MOSI, LOW);
    uint16_t v = 0;
    for (int i = 0; i < 16; i++) {
      digitalWrite(CLK, HIGH);
      delayMicroseconds(1);
      v = (v << 1) | digitalRead(MISO);
      digitalWrite(CLK, LOW);
      delayMicroseconds(1);
    }
    return (v >> 3) & 0x0FFF;
  }

  static int mediana(int* v) {
    for (int i = 1; i < 5; i++)
      for (int j = i; j > 0 && v[j - 1] > v[j]; j--) {
        int t = v[j];
        v[j] = v[j - 1];
        v[j - 1] = t;
      }
    return v[2];
  }
};
