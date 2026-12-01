CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -O2
DEBUG   = -std=c11 -Wall -Wextra -pedantic -g -O0
LDLIBS  =

# Módulos compartilhados (cresce conforme o projeto avança: fila.c, busca.c...)
MODULOS = $(wildcard src/mapa.c src/fila.c src/busca.c)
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
