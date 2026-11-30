CXX      := g++
PACKAGES := sdl2 opus
# OpenCV 4 ou 5: as distribuicoes mais novas (Homebrew, MSYS2, Arch) ja trazem o 5, com pacote opencv5.
# So os modulos que o jogo usa sao ligados; o .pc de algumas distribuicoes lista todos, inclusive os que exigem Qt.
# Sem nenhum .pc utilizavel (o MSYS2 nao instala), os caminhos saem da pasta onde o SDL2 esta instalado,
# que ja vem no formato que o compilador entende.
OPENCV_PC := $(firstword $(foreach v,opencv4 opencv5,$(shell pkg-config --exists $(v) && echo $(v))))
ifneq ($(OPENCV_PC),)
    OPENCV_CFLAGS := $(shell pkg-config --cflags $(OPENCV_PC))
    OPENCV_LIBDIR := $(shell pkg-config --libs-only-L $(OPENCV_PC))
else
    PREFIX        := $(shell pkg-config --variable=prefix sdl2)
    OPENCV_CFLAGS := -I$(firstword $(wildcard $(PREFIX)/include/opencv5 $(PREFIX)/include/opencv4) $(PREFIX)/include/opencv4)
    OPENCV_LIBDIR := -L$(PREFIX)/lib
endif
OPENCV := core dnn freetype highgui imgcodecs imgproc videoio
# No OpenCV 5, boundingRect, moments e getRotationMatrix2D ficam no modulo geometry.
OPENCV += $(if $(findstring opencv5,$(OPENCV_PC) $(OPENCV_CFLAGS)),geometry)
# -ffp-contract=off: sem fundir a*b+c em FMA. O clang do macOS ARM faz isso por padrao, o arredondamento muda
# e a mesma semente gera outra ilha; com isto o mundo sai identico em Linux, Windows e macOS (teste "mundo procedural").
CXXFLAGS := -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Isrc $(shell pkg-config --cflags $(PACKAGES)) $(OPENCV_CFLAGS)
LDLIBS   := $(shell pkg-config --libs $(PACKAGES)) $(OPENCV_LIBDIR) $(addprefix -lopencv_,$(OPENCV))
EXE      := birds

# Linux usa o pacote gl; Windows (MSYS2/MinGW) e macOS ligam o OpenGL e a rede de outro jeito.
ifeq ($(OS),Windows_NT)
    EXE      := birds.exe
    CXXFLAGS += -D_USE_MATH_DEFINES
    # O windres embute o icone no exe; algumas instalacoes so trazem o nome com prefixo. Sem ele, o exe sai sem icone.
    WINDRES  := $(firstword $(shell which windres x86_64-w64-mingw32-windres 2>/dev/null))
    RES      := $(if $(WINDRES),build/birds.res)
    # O windres do MSYS2 procura um pre-processador com prefixo (x86_64-w64-mingw32-gcc) que nao existe la.
    PREPROCESSOR := $(patsubst %g++,%gcc,$(CXX))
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
	$(WINDRES) --preprocessor=$(PREPROCESSOR) --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED \
		-I packaging/windows $< -O coff -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

test: $(EXE)
	./$(EXE) --selftest

clean:
	rm -rf build birds birds.exe

-include $(DEP)

.PHONY: test clean
