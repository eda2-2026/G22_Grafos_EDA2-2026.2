#ifndef BUSCA_H
#define BUSCA_H

/*
 * Buscas de rota no mapa (grafo implícito em grade).
 *
 * As três buscas têm a mesma assinatura e preenchem o mesmo
 * ResultadoBusca, para que o benchmark e a CLI possam trocar de algoritmo
 * sem mudar mais nada:
 *
 *   busca_bfs()               -> src/busca.c  (menor rota)
 *   busca_bfs_bidirecional()  -> src/busca.c  (menor rota, visita menos)
 *   busca_dfs()               -> src/dfs.c    (uma rota qualquer; baseline)
 *
 * Convenções que TODAS as buscas seguem:
 *   - Devolvem 1 se a busca rodou (achando ou não a rota) e 0 se a entrada
 *     é inválida (id fora do mapa) ou faltou memória.
 *   - Se a base ou o paciente estão alagados, a rota não existe
 *     (encontrada = 0), sem erro.
 *   - base == paciente: rota de 1 esquina, encontrada = 1.
 *   - `visitados` = quantas esquinas foram MARCADAS como visitadas
 *     (cada esquina conta no máximo uma vez). É a métrica principal do
 *     benchmark, então precisa ser contada do mesmo jeito em todas.
 *   - `rota` vai da base ao paciente, inclusive os dois. `tamanho` é o
 *     número de esquinas; o número de quarteirões é tamanho - 1.
 *   - O resultado deve ser liberado com busca_liberar().
 */

#include "mapa.h"

typedef struct {
    int encontrada;   /* 1 se existe rota, 0 se o paciente está isolado */
    int *rota;        /* ids da base até o paciente; NULL se não encontrada */
    int tamanho;      /* esquinas na rota (0 se não encontrada) */
    long visitados;   /* esquinas marcadas durante a busca */
} ResultadoBusca;

/* BFS clássica: garante a rota com menos quarteirões. */
int busca_bfs(const Mapa *m, int base, int paciente, ResultadoBusca *res);

/*
 * BFS bidirecional: uma BFS a partir da base e outra a partir do paciente.
 * A cada rodada expande uma camada inteira da fronteira MENOR. Quando uma
 * camada toca a outra busca, termina a camada e fica com o melhor encontro.
 * Garante a mesma rota mínima (em quarteirões) da busca_bfs().
 */
int busca_bfs_bidirecional(const Mapa *m, int base, int paciente, ResultadoBusca *res);

/* DFS com pilha explícita: acha uma rota, sem garantia de ser a menor. */
int busca_dfs(const Mapa *m, int base, int paciente, ResultadoBusca *res);

/*
 * Reconstrói a rota origem -> destino seguindo pai[] a partir do destino
 * (pai[origem] = -1). Escreve em res->rota/res->tamanho e põe
 * res->encontrada = 1. Devolve 1 se deu certo, 0 se faltou memória ou se
 * pai[] não leva do destino até a origem.
 * Útil para qualquer busca que guarde pais (BFS e DFS).
 */
int busca_reconstruir_rota(const int *pai, int total, int origem, int destino,
                           ResultadoBusca *res);

/* Libera a rota e zera o resultado (pode ser chamada mais de uma vez). */
void busca_liberar(ResultadoBusca *res);

#endif