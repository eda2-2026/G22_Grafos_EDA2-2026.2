/* tools/gerador.c
 *
 * Gera um mapa de cidade LINHASxCOLUNAS com uma porcentagem de esquinas
 * alagadas, escolhidas por um gerador pseudoaleatorio proprio (xorshift32)
 * com semente fixa — rodar de novo com a mesma semente gera o MESMO mapa.
 *
 * Nao usamos rand(): no Windows ele so vai ate 32767, o que estragaria a
 * distribuicao em mapas grandes e quebraria a reprodutibilidade entre sistemas.
 *
 * Uso:
 *   gerador <linhas> <colunas> <pct_alagamento 0-100> [semente]
 *
 * Escreve o mapa (formato "L C" + grade de '.'/'#') na saida padrao:
 *   gerador 50 50 20 42 > dados/mapa_50x50.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "mapa.h"

static uint32_t rng_estado = 1;

static uint32_t xorshift32(void) {
    uint32_t x = rng_estado;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_estado = x;
    return x;
}

int main(int argc, char **argv) {
    if (argc < 4 || argc > 5) {
        fprintf(stderr, "uso: %s <linhas> <colunas> <pct_alagamento 0-100> [semente]\n",
                argv[0]);
        return 1;
    }
    int linhas  = atoi(argv[1]);
    int colunas = atoi(argv[2]);
    int pct     = atoi(argv[3]);
    uint32_t semente = (argc == 5) ? (uint32_t)strtoul(argv[4], NULL, 10) : 42u;

    if (linhas <= 0 || colunas <= 0) {
        fprintf(stderr, "erro: linhas e colunas devem ser maiores que zero\n");
        return 1;
    }
    if (pct < 0 || pct > 100) {
        fprintf(stderr, "erro: a porcentagem de alagamento deve estar entre 0 e 100\n");
        return 1;
    }
    rng_estado = semente ? semente : 1u;   /* estado do xorshift nao pode ser 0 */

    Mapa *m = mapa_criar(linhas, colunas);
    if (m == NULL) {
        fprintf(stderr, "erro: memoria insuficiente para o mapa\n");
        return 1;
    }

    int total = mapa_total(m);
    for (int id = 0; id < total; id++) {
        if ((int)(xorshift32() % 100) < pct) {
            mapa_alagar(m, id);
        }
    }

    mapa_salvar(m, stdout);
    mapa_liberar(m);
    return 0;
}
