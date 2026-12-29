// Cadê o Bichinho? Lógica e desenho do jogo (independente do hardware)
#pragma once
#include <LovyanGFX.hpp>
#include "plataforma.h"

class Jogo {
 public:
  Jogo(LovyanGFX* tela, Plataforma* plat) : _tela(tela), _p(plat) {}
  bool iniciar();  // aloca memória; retorna false se faltar RAM
  void passo();    // chame em loop (~30 vezes por segundo)

  // usado pelo simulador / depuração
  const char* estadoTexto() const;
  // posição de um item na tela: certo=true -> resposta certa; senão, um errado / ainda escondido
  bool posicaoItem(bool certo, int& x, int& y) const;
  int alturaFaixa() const { return _faixaH; }

 private:
  LovyanGFX* _tela;
  Plataforma* _p;
  int _faixaH = 0;
};
