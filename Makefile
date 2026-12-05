CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -O2
DEBUG   = -std=c11 -Wall -Wextra -pedantic -g -O0
LDLIBS  =

# Quando a DFS (src/dfs.c) existir, a CLI e o benchmark passam a oferecê-la
ifneq ($(wildcard src/dfs.c),)
CFLAGS += -DTEM_DFS
DEBUG  += -DTEM_DFS
endif

# Módulos compartilhados: todo src/*.c que não é programa (mapa, fila, busca, dfs...)
MODULOS = $(filter-out src/rota.c src/benchmark.c,$(wildcard src/*.c))
OBJS    = $(MODULOS:.c=.o)

# Executáveis: cada um só entra no build quando o seu .c já existe
PROGS   = $(if $(wildcard src/rota.c),rota) \
          $(if $(wildcard src/benchmark.c),benchmark) \
          $(if $(wildcard tools/gerador.c),gerador)
TESTES  = $(patsubst test/%.c,%,$(wildcard test/test_*.c))

.PHONY: all test debug clean

all: $(OBJS) $(PROGS)

src/%.o: src/%.c $(wildcard src/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

rota: src/rota.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

benchmark: src/benchmark.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

gerador: tools/gerador.c $(OBJS)
	$(CC) $(CFLAGS) -Isrc $^ -o $@ $(LDLIBS)

test_%: test/test_%.c $(MODULOS)
	$(CC) $(DEBUG) -Isrc $^ -o $@ $(LDLIBS)

test: $(TESTES)
	@for t in $(TESTES); do echo "== $$t"; ./$$t || exit 1; done

debug: CFLAGS = $(DEBUG)
debug: clean all

clean:
	rm -f src/*.o rota benchmark gerador test_*