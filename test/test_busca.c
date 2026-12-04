/* test/test_busca.c
 *
 * Corretude das três buscas (DFS, BFS, BFS bidirecional) sobre o mesmo mapa.
 * Verifica que:
 *   - toda rota devolvida é válida (começa na base, termina no paciente,
 *     só passa por esquinas livres e cada passo é entre vizinhas);
 *   - BFS e BFS bidirecional dão rotas do MESMO tamanho (as duas são ótimas);
 *   - a DFS acha uma rota, não necessariamente a menor (tamanho >= o da BFS);
 *   - as três concordam em achar ou não a rota (paciente isolado);
 *   - a bidirecional visita menos esquinas que a BFS num mapa aberto;
 *   - casos de borda: base == paciente, base alagada, id inválido.
 */
#include "busca.h"
#include <stdio.h>
#include <stdlib.h>

static int total = 0, passaram = 0;
static void checa(const char *nome, int cond) {
    total++;
    if (cond) { passaram++; printf("  [ok]     %s\n", nome); }
    else      {             printf("  [FALHOU] %s\n", nome); }
}

/* Uma rota é válida se começa na base, termina no paciente, só tem esquinas
   livres e cada par consecutivo são vizinhas no mapa. */
static int rota_valida(const Mapa *m, const ResultadoBusca *r, int base, int paciente) {
    if (!r->encontrada || r->rota == NULL || r->tamanho < 1) return 0;
    if (r->rota[0] != base || r->rota[r->tamanho - 1] != paciente) return 0;
    for (int i = 0; i < r->tamanho; i++)
        if (!mapa_livre(m, r->rota[i])) return 0;
    for (int i = 1; i < r->tamanho; i++) {
        int viz[4], n = mapa_vizinhos(m, r->rota[i - 1], viz), adj = 0;
        for (int k = 0; k < n; k++) if (viz[k] == r->rota[i]) adj = 1;
        if (!adj) return 0;
    }
    return 1;
}

int main(void) {
    printf("== Testes das buscas (DFS, BFS, BFS bidirecional) ==\n");
    ResultadoBusca d = {0}, b = {0}, bi = {0};

    /* ---------- A. mapa aberto 10x10, canto a canto ---------- */
    {
        Mapa *m = mapa_criar(10, 10);
        int base = mapa_id(m, 0, 0), pac = mapa_id(m, 9, 9);
        busca_dfs(m, base, pac, &d);
        busca_bfs(m, base, pac, &b);
        busca_bfs_bidirecional(m, base, pac, &bi);

        checa("A: as tres acham rota", d.encontrada && b.encontrada && bi.encontrada);
        checa("A: rota da DFS valida", rota_valida(m, &d, base, pac));
        checa("A: rota da BFS valida", rota_valida(m, &b, base, pac));
        checa("A: rota da bidirecional valida", rota_valida(m, &bi, base, pac));
        checa("A: BFS e otima (19 esquinas)", b.tamanho == 19);
        checa("A: bidirecional tem o mesmo tamanho otimo", bi.tamanho == b.tamanho);
        checa("A: DFS acha rota >= a otima", d.tamanho >= b.tamanho);
        checa("A: visitados >= tamanho da rota (BFS)", b.visitados >= b.tamanho);
        busca_liberar(&d); busca_liberar(&b); busca_liberar(&bi);
        mapa_liberar(m);
    }

    /* ---------- B. parede com passagem: forca um desvio ---------- */
    {
        Mapa *m = mapa_criar(15, 15);
        for (int l = 0; l <= 13; l++) mapa_alagar(m, mapa_id(m, l, 7));  /* coluna 7 so livre na linha 14 */
        int base = mapa_id(m, 0, 0), pac = mapa_id(m, 0, 14);
        busca_dfs(m, base, pac, &d);
        busca_bfs(m, base, pac, &b);
        busca_bfs_bidirecional(m, base, pac, &bi);

        checa("B: as tres acham rota (com desvio)", d.encontrada && b.encontrada && bi.encontrada);
        checa("B: rota da DFS valida", rota_valida(m, &d, base, pac));
        checa("B: rota da BFS valida", rota_valida(m, &b, base, pac));
        checa("B: rota da bidirecional valida", rota_valida(m, &bi, base, pac));
        checa("B: BFS e bidirecional concordam no tamanho otimo", b.tamanho == bi.tamanho);
        checa("B: DFS >= otima", d.tamanho >= b.tamanho);
        busca_liberar(&d); busca_liberar(&b); busca_liberar(&bi);
        mapa_liberar(m);
    }

    /* ---------- C. paciente isolado: cercado de alagamento ---------- */
    {
        Mapa *m = mapa_criar(10, 10);
        int pac = mapa_id(m, 4, 4);
        mapa_alagar(m, mapa_id(m, 3, 4));
        mapa_alagar(m, mapa_id(m, 5, 4));
        mapa_alagar(m, mapa_id(m, 4, 3));
        mapa_alagar(m, mapa_id(m, 4, 5));
        int base = mapa_id(m, 0, 0);
        busca_dfs(m, base, pac, &d);
        busca_bfs(m, base, pac, &b);
        busca_bfs_bidirecional(m, base, pac, &bi);
        checa("C: as tres dizem paciente isolado (sem rota)",
              !d.encontrada && !b.encontrada && !bi.encontrada);
        busca_liberar(&d); busca_liberar(&b); busca_liberar(&bi);
        mapa_liberar(m);
    }

    /* ---------- D. base == paciente: rota de 1 esquina ---------- */
    {
        Mapa *m = mapa_criar(5, 5);
        int p = mapa_id(m, 2, 2);
        busca_dfs(m, p, p, &d);
        busca_bfs(m, p, p, &b);
        busca_bfs_bidirecional(m, p, p, &bi);
        checa("D: base==paciente da rota de 1 esquina nas tres",
              d.encontrada && d.tamanho == 1 &&
              b.encontrada && b.tamanho == 1 &&
              bi.encontrada && bi.tamanho == 1);
        busca_liberar(&d); busca_liberar(&b); busca_liberar(&bi);
        mapa_liberar(m);
    }

    /* ---------- E. base alagada: sem rota, sem erro ---------- */
    {
        Mapa *m = mapa_criar(5, 5);
        int base = mapa_id(m, 0, 0), pac = mapa_id(m, 4, 4);
        mapa_alagar(m, base);
        int ok = busca_dfs(m, base, pac, &d);
        checa("E: base alagada -> rodou (1) e sem rota (0)", ok == 1 && d.encontrada == 0);
        busca_liberar(&d);
        mapa_liberar(m);
    }

    /* ---------- F. id invalido: a busca recusa (devolve 0) ---------- */
    {
        Mapa *m = mapa_criar(5, 5);
        int ok = busca_dfs(m, 0, mapa_total(m) + 5, &d);
        checa("F: id fora do mapa -> DFS devolve 0", ok == 0);
        busca_liberar(&d);
        mapa_liberar(m);
    }

    /* ---------- G. a melhoria: num mapa grande com base e paciente no
       interior, a bidirecional visita bem menos esquinas que a BFS ---------- */
    {
        Mapa *m = mapa_criar(200, 200);
        int base = mapa_id(m, 100, 70), pac = mapa_id(m, 100, 130);
        busca_bfs(m, base, pac, &b);
        busca_bfs_bidirecional(m, base, pac, &bi);
        checa("G: BFS e bidirecional acham a mesma rota otima",
              b.encontrada && b.tamanho == bi.tamanho);
        checa("G: bidirecional visita bem menos que a BFS (interior)",
              bi.visitados < b.visitados);
        printf("     (BFS visitou %ld, bidirecional %ld esquinas)\n",
               b.visitados, bi.visitados);
        busca_liberar(&b); busca_liberar(&bi);
        mapa_liberar(m);
    }

    printf("\n== Resumo: %d/%d passaram ==\n", passaram, total);
    if (passaram == total) { printf("RESULTADO: SUCESSO\n"); return 0; }
    printf("RESULTADO: FALHA\n");
    return 1;
}
