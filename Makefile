CXX      := g++
PACKAGES := sdl2 opus
OPENCV   := core dnn freetype highgui imgcodecs imgproc videoio
# Sem um opencv4.pc utilizavel (MSYS2 nao instala; o do Homebrew pode exigir pacotes ausentes), os caminhos
# sao montados a partir da pasta onde o SDL2 esta instalado, que ja vem no formato que o compilador entende.
ifeq ($(shell pkg-config --exists opencv4 && echo sim),sim)
    PACKAGES += opencv4
else
    PREFIX          := $(shell pkg-config --variable=prefix sdl2)
    CXXFLAGS_OPENCV := -I$(PREFIX)/include/opencv4
    LDLIBS_OPENCV   := -L$(PREFIX)/lib $(addprefix -lopencv_,$(OPENCV))
endif
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc $(shell pkg-config --cflags $(PACKAGES)) $(CXXFLAGS_OPENCV)
LDLIBS   := $(shell pkg-config --libs $(PACKAGES)) $(LDLIBS_OPENCV)
EXE      := birds

# Linux usa o pacote gl; Windows (MSYS2/MinGW) e macOS ligam o OpenGL e a rede de outro jeito.
ifeq ($(OS),Windows_NT)
    EXE      := birds.exe
    CXXFLAGS += -D_USE_MATH_DEFINES
    RES      := build/birds.res
    # Por padrao o console fica aberto para ver a saida dos testes; "make GUI=1" gera o exe do instalador, sem console.
    LDLIBS   += -lopengl32 -lws2_32 -liphlpapi $(if $(GUI),-mwindows,-mconsole)
else ifeq ($(shell uname -s),Darwin)
    CXX      := clang++
    LDLIBS   += -framework OpenGL -lpthread
else
    LDLIBS   += $(shell pkg-config --libs gl) -lpthread
endif

SRC      := $(shell find src -name '*.cpp')
OBJ      := $(SRC:src/%.cpp=build/%.o)
DEP      := $(OBJ:.o=.d)

$(EXE): $(OBJ) $(RES)
	$(CXX) $(OBJ) $(RES) -o $@ $(LDLIBS)

build/birds.res: packaging/windows/birds.rc packaging/windows/birds.ico
	@mkdir -p build
	windres -I packaging/windows $< -O coff -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

test: $(EXE)
	./$(EXE) --selftest

clean:
	rm -rf build birds birds.exe

-include $(DEP)

.PHONY: test clean
