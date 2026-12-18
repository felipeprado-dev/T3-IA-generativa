CC = gcc
RAYLIB_PATH ?= C:/raylib

ifeq ($(OS),Windows_NT)
	CFLAGS = -Wall -Iraylib/include -I$(RAYLIB_PATH)/include -I$(RAYLIB_PATH)/raylib/src
	LDFLAGS = -Lraylib/lib -L$(RAYLIB_PATH)/lib -L$(RAYLIB_PATH)/raylib/src
	LDLIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
else ifeq ($(shell uname -s),Darwin)
	CFLAGS = -Wall -Iraylib/include -I/opt/homebrew/include -I/usr/local/include
	LDFLAGS = -Lraylib/lib -L/opt/homebrew/lib -L/usr/local/lib
	LDLIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreAudio -framework CoreVideo
else
	CFLAGS = -Wall -Iraylib/include -I/usr/local/include
	LDFLAGS = -Lraylib/lib -L/usr/local/lib -Wl,-rpath,/usr/local/lib
	LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

ifeq ($(shell echo "sh"),sh)
	MKDIR_BUILD = mkdir -p build
	RM_CLEAN = rm -rf build jogo.exe test_batalha.exe test_baralho.exe test_personagem.exe test_turno.exe test_equipe.exe test_efeitos.exe simular.exe test_interface.exe test_estatisticas.exe test_recorde.exe test_acessibilidade.exe test_placar.exe recorde_teste*.txt acessibilidade_teste.txt placar_teste.txt
	RUN_JOGO = ./jogo.exe
	RUN_TESTS = ./test_personagem.exe && ./test_turno.exe && ./test_batalha.exe && ./test_baralho.exe
else
	MKDIR_BUILD = if not exist build mkdir build
	RM_CLEAN = if exist build rmdir /s /q build & if exist test_interface.exe del /q test_interface.exe & if exist simular.exe del /q simular.exe & if exist test_estatisticas.exe del /q test_estatisticas.exe & if exist test_recorde.exe del /q test_recorde.exe & if exist test_acessibilidade.exe del /q test_acessibilidade.exe & if exist test_placar.exe del /q test_placar.exe & if exist test_efeitos.exe del /q test_efeitos.exe & if exist test_equipe.exe del /q test_equipe.exe & if exist jogo.exe del /q jogo.exe & if exist test_batalha.exe del /q test_batalha.exe & if exist test_baralho.exe del /q test_baralho.exe & if exist test_personagem.exe del /q test_personagem.exe & if exist test_turno.exe del /q test_turno.exe
	RUN_JOGO = .\jogo.exe
	RUN_TESTS = .\test_personagem.exe && .\test_turno.exe && .\test_batalha.exe && .\test_baralho.exe
endif

OBJS = build/personagem.o build/turno.o build/main.o build/carta.o build/batalha.o build/baralho.o build/jogo.o build/interface.o build/efeitos.o build/animacao.o build/nivel.o build/audio.o build/estatisticas.o build/recorde.o build/acessibilidade.o build/narracao.o build/placar.o

.PHONY: all run test clean

all: jogo.exe

jogo.exe: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o jogo.exe $(LDFLAGS) $(LDLIBS)

build/personagem.o: src/personagem.c src/personagem.h | build
	$(CC) $(CFLAGS) -c src/personagem.c -o build/personagem.o

build/turno.o: src/turno.c src/turno.h src/personagem.h | build
	$(CC) $(CFLAGS) -c src/turno.c -o build/turno.o

build/carta.o: src/carta.c src/carta.h | build
	$(CC) $(CFLAGS) -c src/carta.c -o build/carta.o

build/batalha.o: src/batalha.c src/batalha.h src/personagem.h src/turno.h | build
	$(CC) $(CFLAGS) -c src/batalha.c -o build/batalha.o

build/jogo.o: src/jogo.c src/jogo.h src/batalha.h src/baralho.h src/carta.h src/personagem.h src/turno.h | build
	$(CC) $(CFLAGS) -c src/jogo.c -o build/jogo.o

build/interface.o: src/interface.c src/interface.h src/jogo.h src/batalha.h src/baralho.h src/carta.h src/personagem.h src/turno.h | build
	$(CC) $(CFLAGS) -c src/interface.c -o build/interface.o

build/main.o: src/main.c src/jogo.h src/interface.h src/personagem.h src/turno.h src/carta.h src/batalha.h src/baralho.h | build
	$(CC) $(CFLAGS) -c src/main.c -o build/main.o

test_personagem.exe: tests/test_personagem.c build/personagem.o
	$(CC) $(CFLAGS) tests/test_personagem.c build/personagem.o -o test_personagem.exe

test_turno.exe: tests/test_turno.c build/turno.o build/personagem.o
	$(CC) $(CFLAGS) tests/test_turno.c build/turno.o build/personagem.o -o test_turno.exe

test_batalha.exe: tests/test_batalha.c build/batalha.o build/personagem.o build/turno.o
	$(CC) $(CFLAGS) tests/test_batalha.c build/batalha.o build/personagem.o build/turno.o -o test_batalha.exe

test_baralho.exe: tests/test_baralho.c build/baralho.o
	$(CC) $(CFLAGS) tests/test_baralho.c build/baralho.o -o test_baralho.exe

test: test_placar.exe test_acessibilidade.exe test_recorde.exe test_estatisticas.exe test_caminhos.exe test_campanha.exe test_efeitos.exe test_equipe.exe test_personagem.exe test_turno.exe test_batalha.exe test_baralho.exe
	$(RUN_TESTS) && ./test_equipe.exe && ./test_efeitos.exe && ./test_campanha.exe && ./test_caminhos.exe && ./test_estatisticas.exe && ./test_recorde.exe && ./test_acessibilidade.exe && ./test_placar.exe

build/baralho.o: src/baralho.c src/baralho.h | build
	$(CC) $(CFLAGS) -c src/baralho.c -o build/baralho.o

build:
	$(MKDIR_BUILD)

run: jogo.exe
	$(RUN_JOGO)

clean:
	$(RM_CLEAN)
test_equipe.exe: tests/test_equipe.c build/nivel.o build/efeitos.o build/estatisticas.o build/jogo.o build/batalha.o build/turno.o build/baralho.o build/personagem.o build/carta.o
	$(CC) $(CFLAGS) $^ -o $@



build/efeitos.o: src/efeitos.c src/efeitos.h src/personagem.h src/carta.h src/batalha.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/animacao.o: src/animacao.c src/animacao.h src/efeitos.h src/personagem.h src/carta.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/jogo.o build/interface.o build/main.o: src/efeitos.h
build/interface.o: src/animacao.h
test_efeitos.exe: tests/test_efeitos.c build/nivel.o build/efeitos.o build/estatisticas.o build/jogo.o build/batalha.o build/turno.o build/baralho.o build/personagem.o build/carta.o
	$(CC) $(CFLAGS) $^ -o $@

simular.exe: tests/simular.c build/nivel.o build/efeitos.o build/estatisticas.o build/jogo.o build/batalha.o build/turno.o build/baralho.o build/personagem.o build/carta.o
	$(CC) $(CFLAGS) $^ -o $@

# Teste gráfico opcional, executado em janela oculta. Gera três capturas na raiz.
test_interface.exe: tests/test_interface.c src/interface.c src/interface.h $(filter-out build/interface.o build/main.o,$(OBJS))
	$(CC) $(CFLAGS) tests/test_interface.c $(filter-out build/interface.o build/main.o,$(OBJS)) -o $@ $(LDFLAGS) $(LDLIBS)


build/recorde.o: src/recorde.c src/recorde.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/estatisticas.o: src/estatisticas.c src/estatisticas.h src/batalha.h src/personagem.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/audio.o: src/audio.c src/audio.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/nivel.o: src/nivel.c src/nivel.h src/personagem.h | build
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJS): $(wildcard src/*.h)
test_recorde.exe: tests/test_recorde.c build/recorde.o
	$(CC) $(CFLAGS) $^ -o $@

test_estatisticas.exe: tests/test_estatisticas.c $(filter-out build/interface.o build/main.o build/animacao.o build/audio.o,$(OBJS))
	$(CC) $(CFLAGS) $^ -o $@

test_campanha.exe: tests/test_campanha.c $(filter-out build/interface.o build/main.o build/animacao.o build/audio.o,$(OBJS))
	$(CC) $(CFLAGS) $^ -o $@


test_caminhos.exe: tests/test_caminhos.c $(filter-out build/interface.o build/main.o build/animacao.o build/audio.o,$(OBJS))
	$(CC) $(CFLAGS) $^ -o $@

simular_caminhos.exe: tests/simular_caminhos.c $(filter-out build/interface.o build/main.o build/animacao.o build/audio.o,$(OBJS))
	$(CC) $(CFLAGS) $^ -o $@

build/acessibilidade.o: src/acessibilidade.c src/acessibilidade.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/narracao.o: src/narracao.c src/narracao.h | build
	$(CC) $(CFLAGS) -c $< -o $@

test_acessibilidade.exe: tests/test_acessibilidade.c build/acessibilidade.o build/narracao.o
	$(CC) $(CFLAGS) $^ -o $@

build/placar.o: src/placar.c src/placar.h src/recorde.h | build
	$(CC) $(CFLAGS) -c $< -o $@

test_placar.exe: tests/test_placar.c build/placar.o build/nivel.o build/efeitos.o build/estatisticas.o build/jogo.o build/batalha.o build/turno.o build/baralho.o build/personagem.o build/carta.o
	$(CC) $(CFLAGS) $^ -o $@
