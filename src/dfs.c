/* src/dfs.c
 *
 * Busca em profundidade (DFS) com PILHA EXPLÍCITA — nunca recursão.
 * Numa grade de milhões de esquinas, a DFS recursiva estouraria a pilha do
 * sistema; a pilha explícita cresce no heap e segura o pior caso.
 *
 * A DFS acha UMA rota da base ao paciente, sem garantia de ser a menor
 * (é o baseline "a vencer" do experimento). Segue as mesmas convenções do
 * busca.h que a BFS: marca cada esquina ao descobri-la e conta em
 * `visitados` do mesmo jeito, para a comparação do benchmark ser justa.
 */
#include "busca.h"
#include <stdlib.h>

int busca_dfs(const Mapa *m, int base, int paciente, ResultadoBusca *res) {
    if (!m || !res) {
        return 0;
    }
    res->encontrada = 0;
    res->rota = NULL;
    res->tamanho = 0;
    res->visitados = 0;

    int total = mapa_total(m);
    if (base < 0 || base >= total || paciente < 0 || paciente >= total) {
        return 0;                                   /* entrada inválida */
    }
    if (!mapa_livre(m, base) || !mapa_livre(m, paciente)) {
        return 1;                                   /* sem rota, mas sem erro */
    }
    if (base == paciente) {
        res->rota = malloc(sizeof(int));
        if (!res->rota) {
            return 0;
        }
        res->rota[0] = base;
        res->tamanho = 1;
        res->encontrada = 1;
        res->visitados = 1;
        return 1;
    }

    unsigned char *visitado = calloc((size_t)total, 1);
    int *pai   = malloc((size_t)total * sizeof(int));
    int *pilha = malloc((size_t)total * sizeof(int));
    if (!visitado || !pai || !pilha) {
        free(visitado);
        free(pai);
        free(pilha);
        return 0;
    }

    int topo = 0;
    visitado[base] = 1;
    pai[base] = -1;
    res->visitados = 1;
    pilha[topo++] = base;

    int achou = 0;
    int viz[4];
    while (!achou && topo > 0) {
        int u = pilha[--topo];                      /* desempilha o topo */
        int n = mapa_vizinhos(m, u, viz);
        for (int i = 0; i < n; i++) {
            int v = viz[i];
            if (visitado[v]) {
                continue;
            }
            visitado[v] = 1;                        /* marca ao descobrir */
            pai[v] = u;
            res->visitados++;
            if (v == paciente) {
                achou = 1;
                break;
            }
            pilha[topo++] = v;   /* cabe: cada esquina entra na pilha uma vez só */
        }
    }

    int ok = 1;
    if (achou) {
        ok = busca_reconstruir_rota(pai, total, base, paciente, res);
    }

    free(visitado);
    free(pai);
    free(pilha);
    return ok;
}
