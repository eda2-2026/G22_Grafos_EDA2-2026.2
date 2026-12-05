/* src/benchmark.c
 *
 * Compara as tres buscas (DFS, BFS, BFS bidirecional) na mesma carga, variando
 * o tamanho da grade e a taxa de alagamento. Para cada combinacao:
 *
 *   - gera um mapa com semente fixa (mesma regra do gerador: cada esquina e
 *     alagada com probabilidade pct, via xorshift32 reprodutivel);
 *   - sorteia ate 50 pares base->paciente COM rota e ate 10 pares ISOLADOS;
 *   - roda os tres algoritmos em cada par e mede:
 *       * esquinas visitadas  (metrica principal: deterministica, nao depende
 *         da maquina);
 *       * tamanho da rota      (e, para a DFS, o quanto passa do otimo da BFS);
 *       * tempo por consulta   (media de repeticoes ate acumular tempo medivel).
 *
 * Saida: resultados/benchmark.csv
 *
 * Uso:   benchmark [grande]     (grande inclui 2000x2000 = 4 milhoes de esquinas)
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "mapa.h"
#include "busca.h"

#define PCTS_N 4
static const int PCTS[PCTS_N] = { 0, 10, 20, 30 };

#define ALVO_CONECTADOS 50
#define ALVO_ISOLADOS   10
#define MAX_TENTATIVAS  2000
#define LIMIAR_CLOCKS   (CLOCKS_PER_SEC / 20)   /* ~50 ms por medicao de tempo */

typedef enum { ALG_DFS, ALG_BFS, ALG_BID, ALG_N } Alg;
static const char *NOME_ALG[ALG_N] = { "dfs", "bfs", "bidirecional" };

static int roda(Alg a, const Mapa *m, int base, int pac, ResultadoBusca *res) {
    switch (a) {
        case ALG_DFS: return busca_dfs(m, base, pac, res);
        case ALG_BFS: return busca_bfs(m, base, pac, res);
        default:      return busca_bfs_bidirecional(m, base, pac, res);
    }
}

/* ---- PRNG xorshift32 (reprodutivel, igual ao gerador) ---- */
static uint32_t rng;
static uint32_t prox(void) {
    uint32_t x = rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; rng = x; return x;
}

/* Gera um mapa LxL com pct% de alagamento, semente fixa. */
static Mapa *gerar_mapa(int lado, int pct, uint32_t semente) {
    Mapa *m = mapa_criar(lado, lado);
    if (!m) return NULL;
    rng = semente ? semente : 1u;
    int total = mapa_total(m);
    for (int id = 0; id < total; id++)
        if ((int)(prox() % 100) < pct) mapa_alagar(m, id);
    return m;
}

static int esquina_livre_aleatoria(const Mapa *m, int total) {
    for (int t = 0; t < 1000; t++) {
        int id = (int)(prox() % (uint32_t)total);
        if (mapa_livre(m, id)) return id;
    }
    return -1;
}

int main(int argc, char **argv) {
    int lados[6], n_lados = 0;
    lados[n_lados++] = 100;
    lados[n_lados++] = 250;
    lados[n_lados++] = 500;
    lados[n_lados++] = 1000;
    if (argc >= 2 && argv[1][0] == 'g') lados[n_lados++] = 2000;

    FILE *csv = fopen("resultados/benchmark.csv", "w");
    if (!csv) { fprintf(stderr, "erro: nao consegui abrir resultados/benchmark.csv\n"); return 1; }
    fprintf(csv, "lado,V,alagamento,algoritmo,caso,n_pares,visitados_med,rota_med,tempo_ms_med\n");

    printf("Benchmark de rotas (DFS x BFS x bidirecional)\n");

    for (int li = 0; li < n_lados; li++) {
        int lado = lados[li];
        for (int pi = 0; pi < PCTS_N; pi++) {
            int pct = PCTS[pi];
            uint32_t sem_mapa = 1000003u * (uint32_t)lado + 101u * (uint32_t)pct + 7u;
            Mapa *m = gerar_mapa(lado, pct, sem_mapa);
            if (!m) { fprintf(stderr, "sem memoria em %dx%d\n", lado, lado); return 1; }
            int V = mapa_total(m);

            int base_con[ALVO_CONECTADOS], pac_con[ALVO_CONECTADOS];
            int n_con = 0, n_iso = 0;
            double soma_vis_con[ALG_N] = {0}, soma_rota_con[ALG_N] = {0};
            double soma_vis_iso[ALG_N] = {0};

            rng = 2654435761u ^ sem_mapa;   /* semente do sorteio de pares */
            int tent = 0;
            while ((n_con < ALVO_CONECTADOS || (pct > 0 && n_iso < ALVO_ISOLADOS))
                   && tent < MAX_TENTATIVAS) {
                tent++;
                int base = esquina_livre_aleatoria(m, V);
                int pac  = esquina_livre_aleatoria(m, V);
                if (base < 0 || pac < 0 || base == pac) continue;

                ResultadoBusca rb = {0};
                busca_bfs(m, base, pac, &rb);
                int conectado = rb.encontrada;
                busca_liberar(&rb);

                if (conectado && n_con < ALVO_CONECTADOS) {
                    for (int a = 0; a < ALG_N; a++) {
                        ResultadoBusca r = {0};
                        roda((Alg)a, m, base, pac, &r);
                        soma_vis_con[a]  += (double)r.visitados;
                        soma_rota_con[a] += (double)r.tamanho;
                        busca_liberar(&r);
                    }
                    base_con[n_con] = base; pac_con[n_con] = pac; n_con++;
                } else if (!conectado && pct > 0 && n_iso < ALVO_ISOLADOS) {
                    for (int a = 0; a < ALG_N; a++) {
                        ResultadoBusca r = {0};
                        roda((Alg)a, m, base, pac, &r);
                        soma_vis_iso[a] += (double)r.visitados;
                        busca_liberar(&r);
                    }
                    n_iso++;
                }
            }

            /* tempo medio por consulta (so pares conectados), medido repetindo
               o lote ate acumular tempo suficiente */
            double tempo_ms[ALG_N] = {0};
            for (int a = 0; a < ALG_N && n_con > 0; a++) {
                clock_t acc = 0; int reps = 0;
                while (acc < LIMIAR_CLOCKS) {
                    clock_t t0 = clock();
                    for (int k = 0; k < n_con; k++) {
                        ResultadoBusca r = {0};
                        roda((Alg)a, m, base_con[k], pac_con[k], &r);
                        busca_liberar(&r);
                    }
                    acc += clock() - t0;
                    reps++;
                }
                tempo_ms[a] = (double)acc * 1000.0 / CLOCKS_PER_SEC / reps / n_con;
            }

            for (int a = 0; a < ALG_N; a++) {
                if (n_con > 0)
                    fprintf(csv, "%d,%d,%d,%s,conectado,%d,%.1f,%.2f,%.5f\n",
                            lado, V, pct, NOME_ALG[a], n_con,
                            soma_vis_con[a] / n_con, soma_rota_con[a] / n_con, tempo_ms[a]);
                if (n_iso > 0)
                    fprintf(csv, "%d,%d,%d,%s,isolado,%d,%.1f,0,0\n",
                            lado, V, pct, NOME_ALG[a], n_iso, soma_vis_iso[a] / n_iso);
            }

            printf("  %dx%d (V=%d) alag=%2d%%: %d pares com rota, %d isolados\n",
                   lado, lado, V, pct, n_con, n_iso);
            fflush(stdout);
            mapa_liberar(m);
        }
    }

    fclose(csv);
    printf("\nResultados em resultados/benchmark.csv\n");
    return 0;
}
