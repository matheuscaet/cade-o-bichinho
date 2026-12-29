// Interface entre o jogo e o hardware.
// No ESP32 é implementada em CadeOBichinho.ino; no PC, pelo simulador.
#pragma once
#include <stdint.h>
#include "assets.h"

struct Config {
  uint8_t volume = 6;         // 0..10
  uint8_t brilho = 4;         // 1..5
  uint8_t sensibilidade = 3;  // 1 (precisa apertar forte) .. 5 (toque bem leve)
  uint8_t escolhas = 0;       // 0 = automático, 2 ou 3
  uint8_t limiteMin = 15;     // 0 = sem limite
  bool calibrado = false;
  float cal[6] = {0.0914f, 0, -18.3f, 0, 0.0674f, -16.2f};  // tela = A * bruto (afim)
};

class Plataforma {
 public:
  virtual ~Plataforma() = default;
  virtual uint32_t ms() = 0;
  virtual uint32_t aleatorio() = 0;

  // Leitura crua do touch: retorna a pressão (0 = sem toque) e a posição bruta
  virtual int toqueBruto(int& rx, int& ry) = 0;
  virtual bool botaoPais() = 0;  // botão BOOT apertado agora

  // Toca uma sequência de sons (interrompe o que estiver tocando)
  virtual void falar(const Som* seq, int n) = 0;
  virtual bool falando() = 0;
  virtual void volume(uint8_t v) = 0;

  virtual void brilho(uint8_t nivel0a255) = 0;
  virtual void led(bool r, bool g, bool b) = 0;

  virtual void salvar(const Config& c) = 0;
  virtual void carregar(Config& c) = 0;
};
