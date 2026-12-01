#include "mapa.h"

#include <stdlib.h>
#include <string.h>

/* Deslocamentos na ordem cima, baixo, esquerda, direita */
static const int DL[4] = {-1, 1, 0, 0};
static const int DC[4] = { 0, 0, -1, 1};

/* ======================= Criação e liberação ======================= */

Mapa *mapa_criar(int linhas, int colunas) {
    if (linhas <= 0 || colunas <= 0) {
        return NULL;
    }
    /* evita estouro de int em linhas * colunas */
    if ((long long)linhas * colunas > 100000000LL) {
        return NULL;
    }

    Mapa *m = malloc(sizeof(Mapa));
    if (!m) {
        return NULL;
    }
    m->linhas = linhas;
    m->colunas = colunas;
    m->alagado = calloc((size_t)linhas * (size_t)colunas, sizeof(unsigned char));
    if (!m->alagado) {
        free(m);
        return NULL;
    }
    return m;
}

void mapa_liberar(Mapa *m) {
    if (!m) {
        return;
    }
    free(m->alagado);
    free(m);
}

/* Lê uma linha inteira do arquivo em buf, sem '\n' e sem '\r'.
 * Devolve o tamanho lido, ou -1 no fim do arquivo. */
static int ler_linha(FILE *f, char *buf, int cap) {
    int n = 0;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
        if (ch == '\r') {
            continue;
        }
        if (n < cap - 1) {
            buf[n] = (char)ch;
        }
        n++;
    }
    if (ch == EOF && n == 0) {
        return -1;
    }
    buf[n < cap ? n : cap - 1] = '\0';
    return n;
}

Mapa *mapa_carregar(const char *caminho) {
    FILE *f = fopen(caminho, "r");
    if (!f) {
        fprintf(stderr, "Erro: nao foi possivel abrir '%s'\n", caminho);
        return NULL;
    }

    int linhas, colunas;
    if (fscanf(f, "%d %d", &linhas, &colunas) != 2 || linhas <= 0 || colunas <= 0) {
        fprintf(stderr, "Erro: cabecalho invalido em '%s' (esperado: LINHAS COLUNAS)\n", caminho);
        fclose(f);
        return NULL;
    }
    /* descarta o resto da linha do cabeçalho */
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
    }

    Mapa *m = mapa_criar(linhas, colunas);
    if (!m) {
        fprintf(stderr, "Erro: mapa %dx%d invalido ou sem memoria\n", linhas, colunas);
        fclose(f);
        return NULL;
    }

    char *buf = malloc((size_t)colunas + 2);
    if (!buf) {
        mapa_liberar(m);
        fclose(f);
        return NULL;
    }

    for (int l = 0; l < linhas; l++) {
        int n = ler_linha(f, buf, colunas + 2);
        if (n != colunas) {
            if (n < 0) {
                fprintf(stderr, "Erro: '%s' tem %d linhas de mapa, esperado %d\n", caminho, l, linhas);
            } else {
                fprintf(stderr, "Erro: linha %d de '%s' tem %d colunas, esperado %d\n",
                        l + 2, caminho, n, colunas);
            }
            free(buf);
            mapa_liberar(m);
            fclose(f);
            return NULL;
        }
        for (int c = 0; c < colunas; c++) {
            if (buf[c] == MAPA_ALAGADO) {
                m->alagado[l * colunas + c] = 1;
            } else if (buf[c] != MAPA_LIVRE) {
                fprintf(stderr, "Erro: caractere '%c' invalido na linha %d, coluna %d de '%s'\n",
                        buf[c], l + 2, c + 1, caminho);
                free(buf);
                mapa_liberar(m);
                fclose(f);
                return NULL;
            }
        }
    }

    free(buf);
    fclose(f);
    return m;
}

int mapa_salvar(const Mapa *m, FILE *saida) {
    if (!m || !saida) {
        return 0;
    }
    if (fprintf(saida, "%d %d\n", m->linhas, m->colunas) < 0) {
        return 0;
    }
    for (int l = 0; l < m->linhas; l++) {
        for (int c = 0; c < m->colunas; c++) {
            fputc(m->alagado[l * m->colunas + c] ? MAPA_ALAGADO : MAPA_LIVRE, saida);
        }
        fputc('\n', saida);
    }
    return ferror(saida) ? 0 : 1;
}

/* ======================= Ids e coordenadas ======================= */

int mapa_total(const Mapa *m) {
    return m->linhas * m->colunas;
}

int mapa_id(const Mapa *m, int linha, int coluna) {
    return linha * m->colunas + coluna;
}

int mapa_linha(const Mapa *m, int id) {
    return id / m->colunas;
}

int mapa_coluna(const Mapa *m, int id) {
    return id % m->colunas;
}

int mapa_dentro(const Mapa *m, int linha, int coluna) {
    return linha >= 0 && linha < m->linhas && coluna >= 0 && coluna < m->colunas;
}

/* ======================= Alagamentos ======================= */

int mapa_livre(const Mapa *m, int id) {
    return id >= 0 && id < mapa_total(m) && !m->alagado[id];
}

void mapa_alagar(Mapa *m, int id) {
    if (id >= 0 && id < mapa_total(m)) {
        m->alagado[id] = 1;
    }
}

void mapa_liberar_esquina(Mapa *m, int id) {
    if (id >= 0 && id < mapa_total(m)) {
        m->alagado[id] = 0;
    }
}

/* ======================= Grafo ======================= */

int mapa_vizinhos(const Mapa *m, int v, int out[4]) {
    if (!mapa_livre(m, v)) {
        return 0;
    }
    int l = mapa_linha(m, v);
    int c = mapa_coluna(m, v);
    int qtd = 0;

    for (int i = 0; i < 4; i++) {
        int nl = l + DL[i];
        int nc = c + DC[i];
        if (!mapa_dentro(m, nl, nc)) {
            continue;
        }
        int u = mapa_id(m, nl, nc);
        if (!m->alagado[u]) {
            out[qtd++] = u;
        }
    }
    return qtd;
}

/* ======================= Desenho ======================= */

void mapa_desenhar(const Mapa *m, const int *rota, int tam_rota,
                   int base, int paciente, FILE *saida) {
    if (!m || !saida) {
        return;
    }

    /* marca as esquinas da rota num vetor auxiliar: O(V + tam_rota) */
    unsigned char *na_rota = NULL;
    if (rota && tam_rota > 0) {
        na_rota = calloc((size_t)mapa_total(m), 1);
        if (na_rota) {
            for (int i = 0; i < tam_rota; i++) {
                if (rota[i] >= 0 && rota[i] < mapa_total(m)) {
                    na_rota[rota[i]] = 1;
                }
            }
        }
    }

    for (int l = 0; l < m->linhas; l++) {
        for (int c = 0; c < m->colunas; c++) {
            int id = mapa_id(m, l, c);
            char ch;
            if (id == base) {
                ch = MAPA_BASE;
            } else if (id == paciente) {
                ch = MAPA_PACIENTE;
            } else if (na_rota && na_rota[id]) {
                ch = MAPA_ROTA;
            } else if (m->alagado[id]) {
                ch = MAPA_ALAGADO;
            } else {
                ch = MAPA_LIVRE;
            }
            fputc(ch, saida);
        }
        fputc('\n', saida);
    }

    free(na_rota);
}
