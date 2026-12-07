# Makefile - Grafo_RotaDeEmergencia (G22 Grafos EDA2 2026.2)
# Funciona no Linux/macOS (make) e no Windows com MinGW (mingw32-make).
#
#   make          compila rota, gerador e benchmark
#   make test     compila e roda todos os testes
#   make clean    apaga executáveis e objetos

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2
DEBUG   = -std=c11 -Wall -Wextra -g -O0
LDLIBS  =

ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  EXE   := .exe
  RUN   := $(subst /,\,./)
  LIMPAR = -del /Q /F $(subst /,\,$1) 2>nul
else
  EXE   :=
  RUN   := ./
  LIMPAR = rm -f $1
  # -pedantic só fora do Windows: os cabeçalhos do Windows geram avisos com ele
  CFLAGS += -pedantic
  DEBUG  += -pedantic
endif

# Quando a DFS (src/dfs.c) existir, a CLI e o benchmark passam a oferecê-la
ifneq ($(wildcard src/dfs.c),)
  CFLAGS += -DTEM_DFS
  DEBUG  += -DTEM_DFS
endif

# Módulos compartilhados: todo src/*.c que não é programa (mapa, fila, busca, dfs...)
MODULOS = $(filter-out src/rota.c src/benchmark.c,$(wildcard src/*.c))
OBJS    = $(MODULOS:.c=.o)

# Executáveis: cada um só entra no build quando o seu .c já existe
PROGS   = $(if $(wildcard src/rota.c),rota$(EXE)) \
          $(if $(wildcard src/benchmark.c),benchmark$(EXE)) \
          $(if $(wildcard tools/gerador.c),gerador$(EXE))
TESTES  = $(patsubst test/%.c,%$(EXE),$(wildcard test/test_*.c))

.PHONY: all test debug clean

all: $(OBJS) $(PROGS)

src/%.o: src/%.c $(wildcard src/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

rota$(EXE): src/rota.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

benchmark$(EXE): src/benchmark.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

gerador$(EXE): tools/gerador.c $(OBJS)
	$(CC) $(CFLAGS) -Isrc $^ -o $@ $(LDLIBS)

test_%$(EXE): test/test_%.c $(MODULOS)
	$(CC) $(DEBUG) -Isrc $^ -o $@ $(LDLIBS)

# Roda cada teste em sequência e para no primeiro que falhar
test: $(TESTES)
	$(foreach t,$(TESTES),$(RUN)$(t) && ) echo Todos os testes passaram.

debug: CFLAGS = $(DEBUG)
debug: clean all

clean:
	$(call LIMPAR,src/*.o rota$(EXE) benchmark$(EXE) gerador$(EXE) test_*$(EXE))