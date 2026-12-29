# Simulador no PC (Linux/macOS). Precisa do SDL2 e da LovyanGFX:
#   sudo apt install libsdl2-dev
#   git clone --depth 1 https://github.com/lovyan03/LovyanGFX ../../LovyanGFX
#   make LGFX=../../LovyanGFX
LGFX ?= ../../LovyanGFX
FW = ../firmware/CadeOBichinho
SIMFLAGS ?= -DJOGO_DE_SOM=1  # o roteiro do demo usa o menu com os 6 jogos
CXXFLAGS = -O2 -std=c++17 -DLGFX_SDL $(SIMFLAGS) -I$(LGFX)/src $(shell sdl2-config --cflags) -w
CFLAGS = -O2 -DLGFX_SDL -I$(LGFX)/src -w
LIBS = $(shell sdl2-config --libs) -lpthread

LGFX_CPP = $(wildcard $(LGFX)/src/lgfx/v1/*.cpp)
LGFX_C = $(wildcard $(LGFX)/src/lgfx/utility/*.c) $(wildcard $(LGFX)/src/lgfx/Fonts/efont/*.c) \
         $(wildcard $(LGFX)/src/lgfx/Fonts/IPA/*.c) $(wildcard $(LGFX)/src/lgfx/Fonts/lvgl/*.c) \
         $(wildcard $(LGFX)/src/lgfx/v1/lv_font/*.c)
OBJ = obj
LGFX_OBJ = $(patsubst $(LGFX)/src/%,$(OBJ)/%.o,$(LGFX_CPP) $(LGFX_C))

sim: sim.cpp $(FW)/jogo.cpp $(FW)/jogo.h $(OBJ)/assets.o $(LGFX_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ sim.cpp $(FW)/jogo.cpp $(OBJ)/assets.o $(LGFX_OBJ) $(LIBS)

$(OBJ)/assets.o: $(FW)/assets.cpp $(FW)/assets.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(OBJ)/%.cpp.o: $(LGFX)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(OBJ)/%.c.o: $(LGFX)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(OBJ) sim

.PHONY: clean
