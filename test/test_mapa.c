/* test/test_mapa.c
 *
 * Testes de corretude do modulo de mapa (grafo implicito em grade).
 * Usa apenas mapa.h: verifica ids/coordenadas, alagamento, a vizinhanca
 * (bordas, cantos, esquinas alagadas e a ordem cima/baixo/esquerda/direita)
 * e o ciclo salvar -> carregar.
 */
#include "mapa.h"
#include <stdio.h>
#include <stdlib.h>

static int total = 0, passaram = 0;
static void checa(const char *nome, int cond) {
    total++;
    if (cond) { passaram++; printf("  [ok]     %s\n", nome); }
    else      {             printf("  [FALHOU] %s\n", nome); }
}

/* Confere o conteudo de out[] (ja preenchido) contra uma lista esperada. */
static int vizinhos_sao(const int *out, int n, const int *esp, int nesp) {
    if (n != nesp) return 0;
    for (int i = 0; i < n; i++) if (out[i] != esp[i]) return 0;
    return 1;
}

int main(void) {
    printf("== Testes do modulo de mapa ==\n");

    /* ---- ids, coordenadas, dimensoes ---- */
    Mapa *m = mapa_criar(4, 5);           /* 4 linhas, 5 colunas, V = 20 */
    checa("mapa_criar nao retorna NULL", m != NULL);
    checa("mapa_total = linhas*colunas", mapa_total(m) == 20);

    int ok_id = 1;
    for (int l = 0; l < 4 && ok_id; l++)
        for (int c = 0; c < 5; c++) {
            int id = mapa_id(m, l, c);
            if (id != l * 5 + c || mapa_linha(m, id) != l || mapa_coluna(m, id) != c)
                ok_id = 0;
        }
    checa("id <-> (linha,coluna) consistente", ok_id);

    checa("mapa_dentro aceita (0,0) e (3,4)", mapa_dentro(m, 0, 0) && mapa_dentro(m, 3, 4));
    checa("mapa_dentro rejeita fora", !mapa_dentro(m, -1, 0) && !mapa_dentro(m, 4, 0)
                                        && !mapa_dentro(m, 0, 5));

    /* ---- alagamento ---- */
    checa("esquina nasce livre", mapa_livre(m, mapa_id(m, 1, 1)));
    mapa_alagar(m, mapa_id(m, 1, 1));
    checa("mapa_alagar bloqueia", !mapa_livre(m, mapa_id(m, 1, 1)));
    mapa_liberar_esquina(m, mapa_id(m, 1, 1));
    checa("mapa_liberar_esquina libera", mapa_livre(m, mapa_id(m, 1, 1)));

    /* ---- vizinhanca: interior tem 4, na ordem cima,baixo,esquerda,direita ---- */
    {
        int v = mapa_id(m, 1, 1), out[4];
        int n = mapa_vizinhos(m, v, out);
        int esp[4] = { mapa_id(m,0,1), mapa_id(m,2,1), mapa_id(m,1,0), mapa_id(m,1,2) };
        checa("interior: 4 vizinhos na ordem cima/baixo/esq/dir",
              vizinhos_sao(out, n, esp, 4));
    }
    /* canto (0,0): so baixo e direita */
    {
        int out[4];
        int n = mapa_vizinhos(m, mapa_id(m, 0, 0), out);
        int esp[2] = { mapa_id(m,1,0), mapa_id(m,0,1) };
        checa("canto (0,0): 2 vizinhos (baixo, direita)", vizinhos_sao(out, n, esp, 2));
    }
    /* canto (3,4): so cima e esquerda */
    {
        int out[4];
        int n = mapa_vizinhos(m, mapa_id(m, 3, 4), out);
        int esp[2] = { mapa_id(m,2,4), mapa_id(m,3,3) };
        checa("canto (3,4): 2 vizinhos (cima, esquerda)", vizinhos_sao(out, n, esp, 2));
    }
    /* borda (0,2): baixo, esquerda, direita (sem cima) */
    {
        int out[4];
        int n = mapa_vizinhos(m, mapa_id(m, 0, 2), out);
        int esp[3] = { mapa_id(m,1,2), mapa_id(m,0,1), mapa_id(m,0,3) };
        checa("borda (0,2): 3 vizinhos (baixo, esq, dir)", vizinhos_sao(out, n, esp, 3));
    }
    /* vizinho alagado e pulado */
    {
        mapa_alagar(m, mapa_id(m, 0, 1));          /* alaga o vizinho 'cima' de (1,1) */
        int out[4];
        int n = mapa_vizinhos(m, mapa_id(m, 1, 1), out);
        int esp[3] = { mapa_id(m,2,1), mapa_id(m,1,0), mapa_id(m,1,2) };
        checa("vizinho alagado e excluido", vizinhos_sao(out, n, esp, 3));
        mapa_liberar_esquina(m, mapa_id(m, 0, 1));
    }
    /* esquina alagada nao tem vizinhos */
    {
        mapa_alagar(m, mapa_id(m, 2, 2));
        int out[4];
        int n = mapa_vizinhos(m, mapa_id(m, 2, 2), out);
        checa("esquina alagada devolve 0 vizinhos", n == 0);
        mapa_liberar_esquina(m, mapa_id(m, 2, 2));
    }
    mapa_liberar(m);

    /* ---- salvar -> carregar preserva o mapa ---- */
    {
        Mapa *a = mapa_criar(6, 7);
        mapa_alagar(a, mapa_id(a, 0, 0));
        mapa_alagar(a, mapa_id(a, 3, 4));
        mapa_alagar(a, mapa_id(a, 5, 6));
        FILE *f = fopen("test_mapa_tmp.txt", "w");
        int gravou = (f != NULL) && mapa_salvar(a, f);
        if (f) fclose(f);
        checa("mapa_salvar grava", gravou);

        Mapa *b = mapa_carregar("test_mapa_tmp.txt");
        int igual = (b != NULL) && b->linhas == a->linhas && b->colunas == a->colunas;
        for (int id = 0; igual && id < mapa_total(a); id++)
            if (mapa_livre(a, id) != mapa_livre(b, id)) igual = 0;
        checa("carregar reproduz o mapa salvo", igual);

        remove("test_mapa_tmp.txt");
        mapa_liberar(a);
        if (b) mapa_liberar(b);
    }

    printf("\n== Resumo: %d/%d passaram ==\n", passaram, total);
    if (passaram == total) { printf("RESULTADO: SUCESSO\n"); return 0; }
    printf("RESULTADO: FALHA\n");
    return 1;
}
