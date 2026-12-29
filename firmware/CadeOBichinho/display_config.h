// Configuração do display da placa ESP32-2432S028 ("Cheap Yellow Display")
//
// Existem versões dessa placa com chips de tela diferentes (ILI9341 ou ST7789),
// mesmo quando o anúncio diz ILI9341. Por isso usamos a detecção automática da
// LovyanGFX para essa placa: ao ligar, ela lê o ID do chip e escolhe a
// configuração certa (pinos, velocidade, rotação, inversão de cores).
//
// O touch é lido por toque_xpt2046.h, por software, para deixar o SPI livre
// para o cartão microSD.
#pragma once

#define LGFX_USE_V1
#define LGFX_SUNTON_ESP32_2432S028  // detecta só as variantes desta placa
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>

// Ajustes finos, só se precisar:
//  - fundo do menu aparece escuro/azulado em vez de creme -> troque para 1
#ifndef DISPLAY_INVERTER_CORES
#define DISPLAY_INVERTER_CORES 0
#endif
//  - imagem de cabeça para baixo -> troque para 1
#ifndef DISPLAY_GIRAR_180
#define DISPLAY_GIRAR_180 0
#endif
