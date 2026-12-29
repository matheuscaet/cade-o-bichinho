// Configuração do display da placa ESP32-2432S028 ("Cheap Yellow Display")
//
// Existem versões dessa placa com chips de tela diferentes (ILI9341, a variante
// "ILI9341_2" das placas com 2 USB, ou ST7789), e cada uma pode precisar de cores
// invertidas ou de vermelho/azul trocados. Nem sempre dá para ler o chip pelo SPI.
//
// DISPLAY_VARIANTE escolhe a configuração da tabela VARIANTES_TELA abaixo.
// Está fixa em 2 (ST7789), a que funcionou na placa testada.
// Se a sua placa for outra, use -1: na primeira vez que liga, o jogo mostra um
// TESTE DE TELA. Tela certa (fundo creme, faixas vermelho / verde / azul)? Toque
// nela. Errada, embaralhada ou preta? Aperte BOOT para tentar a próxima. A escolha
// fica salva (para refazer, segure BOOT ao ligar). Também dá para escolher pelo
// Monitor Serial (115200): digite o número 0 a 11. Depois fixe o número aqui.
//
// O touch é lido por toque_xpt2046.h, por software, para deixar o SPI livre
// para o cartão microSD.
#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#ifndef DISPLAY_VARIANTE
#define DISPLAY_VARIANTE 2
#endif

// Imagem de cabeça para baixo -> troque para 1 (e calibre o toque de novo)
#ifndef DISPLAY_GIRAR_180
#define DISPLAY_GIRAR_180 0
#endif

enum ChipTela : uint8_t { CHIP_ILI9341, CHIP_ILI9341_2, CHIP_ST7789 };
struct VarianteTela {
  ChipTela chip;
  bool inverter;
  bool bgr;
  const char* nome;
};

// Em ordem das mais comuns para as mais raras
static const VarianteTela VARIANTES_TELA[] = {
    {CHIP_ILI9341, false, false, "ILI9341"},
    {CHIP_ILI9341_2, true, false, "ILI9341_2 invertida (placa 2 USB)"},
    {CHIP_ST7789, false, false, "ST7789"},
    {CHIP_ST7789, true, false, "ST7789 invertida"},
    {CHIP_ILI9341, true, false, "ILI9341 invertida"},
    {CHIP_ILI9341_2, false, false, "ILI9341_2"},
    {CHIP_ILI9341, false, true, "ILI9341 BGR"},
    {CHIP_ILI9341_2, true, true, "ILI9341_2 invertida BGR"},
    {CHIP_ST7789, false, true, "ST7789 BGR"},
    {CHIP_ST7789, true, true, "ST7789 invertida BGR"},
    {CHIP_ILI9341, true, true, "ILI9341 invertida BGR"},
    {CHIP_ILI9341_2, false, true, "ILI9341_2 BGR"},
};
static constexpr int NUM_VARIANTES_TELA = sizeof(VARIANTES_TELA) / sizeof(VARIANTES_TELA[0]);

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _ili;
  lgfx::Panel_ILI9341_2 _ili2;
  lgfx::Panel_ST7789 _st;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;

 public:
  // Chame antes de init(). Para trocar de variante, reinicie a placa.
  void escolher(int v) {
    if (v < 0 || v >= NUM_VARIANTES_TELA) v = 0;
    const VarianteTela& var = VARIANTES_TELA[v];
    lgfx::Panel_LCD* p = var.chip == CHIP_ST7789     ? (lgfx::Panel_LCD*)&_st
                         : var.chip == CHIP_ILI9341_2 ? (lgfx::Panel_LCD*)&_ili2
                                                      : (lgfx::Panel_LCD*)&_ili;
    {
      auto cfg = _bus.config();
      cfg.spi_host = HSPI_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = false;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = 14;
      cfg.pin_mosi = 13;
      cfg.pin_miso = 12;
      cfg.pin_dc = 2;
      _bus.config(cfg);
      p->setBus(&_bus);
    }
    {
      auto cfg = p->config();
      cfg.pin_cs = 15;
      cfg.pin_rst = -1;
      cfg.pin_busy = -1;
      cfg.panel_width = 240;
      cfg.panel_height = 320;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = var.inverter;
      cfg.rgb_order = var.bgr;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      p->config(cfg);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl = 21;
      cfg.invert = false;
      cfg.freq = 44100;
      cfg.pwm_channel = 7;
      _light.config(cfg);
      p->setLight(&_light);
    }
    setPanel(p);
  }
};
