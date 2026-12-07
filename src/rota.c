/* src/rota.c
 *
 * CLI do roteador de emergencia.
 *
 * Uso:
 *   rota <mapa.txt> --base L,C --paciente L,C [--algo bfs|bibfs|dfs]
 *        [--alagar L,C]... [--sem-mapa]
 *
 *   --base L,C      esquina da base da ambulancia (linha,coluna; comeca em 0)
 *   --paciente L,C  esquina do paciente
 *   --algo          bfs (padrao), bibfs (BFS bidirecional) ou dfs
 *   --alagar L,C    novo alagamento durante o trajeto; pode repetir.
 *                   Se a esquina estiver na rota atual, a rota e recalculada;
 *                   se nao estiver, a rota continua valida e nada e recalculado.
 *   --sem-mapa      nao desenha o mapa (util em mapas grandes)
 *
 * Exemplo:
 *   ./rota dados/mapa_20x20.txt --base 0,0 --paciente 19,19 --algo bibfs --alagar 18,10
 *
 * Mensagens sem acento de proposito: o console do Windows nem sempre
 * mostra UTF-8 corretamente.
 */
#include "busca.h"
#include "mapa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* Mapas mais largos que isso nao sao desenhados (a linha quebraria no terminal) */
#define MAX_COLUNAS_DESENHO 120

typedef int (*FuncaoBusca)(const Mapa *, int, int, ResultadoBusca *);

typedef struct {
    const char *nome;
    const char *descricao;
    FuncaoBusca funcao;
} Algoritmo;

/* A DFS (src/dfs.c) entra automaticamente quando o arquivo existe:
 * o Makefile define TEM_DFS nesse caso. */
static const Algoritmo ALGORITMOS[] = {
    {"bfs",   "BFS",              busca_bfs},
    {"bibfs", "BFS bidirecional", busca_bfs_bidirecional},
#ifdef TEM_DFS
    {"dfs",   "DFS",              busca_dfs},
#endif
};
static const int QTD_ALGORITMOS = (int)(sizeof(ALGORITMOS) / sizeof(ALGORITMOS[0]));

#define MAX_ALAGAMENTOS 64

static void uso(const char *prog) {
    fprintf(stderr,
            "uso: %s <mapa.txt> --base L,C --paciente L,C [--algo ALGO]\n"
            "          [--alagar L,C]... [--sem-mapa]\n\n"
            "  L,C = linha,coluna (comecando em 0)\n"
            "  ALGO:",
            prog);
    for (int i = 0; i < QTD_ALGORITMOS; i++) {
        fprintf(stderr, " %s", ALGORITMOS[i].nome);
    }
    fprintf(stderr, " (padrao: bfs)\n");
}

/* Relógio de alta resolução, em milissegundos */
static double agora_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER freq, cont;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cont);
    return (double)cont.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);   /* C11 */
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
#endif
}

/* Le "L,C" e converte para id. Devolve 1 se deu certo. */
static int ler_coordenada(const Mapa *m, const char *texto, const char *nome, int *id) {
    int l, c;
    char resto;
    if (sscanf(texto, "%d,%d%c", &l, &c, &resto) != 2) {
        fprintf(stderr, "Erro: %s '%s' invalido (use LINHA,COLUNA, ex.: 3,7)\n", nome, texto);
        return 0;
    }
    if (!mapa_dentro(m, l, c)) {
        fprintf(stderr, "Erro: %s (%d,%d) fora do mapa %dx%d\n",
                nome, l, c, m->linhas, m->colunas);
        return 0;
    }
    *id = mapa_id(m, l, c);
    return 1;
}

static const Algoritmo *achar_algoritmo(const char *nome) {
    for (int i = 0; i < QTD_ALGORITMOS; i++) {
        if (strcmp(ALGORITMOS[i].nome, nome) == 0) {
            return &ALGORITMOS[i];
        }
    }
    return NULL;
}

/* Roda a busca, mede o tempo e imprime a linha de resumo. Devolve 0 se deu erro. */
static int calcular(const Mapa *m, const Algoritmo *alg, int base, int paciente,
                    ResultadoBusca *res) {
    double t0 = agora_ms();
    int ok = alg->funcao(m, base, paciente, res);
    double t1 = agora_ms();
    if (!ok) {
        fprintf(stderr, "Erro: falha na busca (memoria insuficiente?)\n");
        return 0;
    }
    if (res->encontrada) {
        printf("ROTA ENCONTRADA (%s) - %d quarteiroes | esquinas visitadas: %ld | %.3f ms\n",
               alg->descricao, res->tamanho - 1, res->visitados, t1 - t0);
    } else if (!mapa_livre(m, base)) {
        printf("BASE ALAGADA - a ambulancia nao consegue sair\n");
    } else if (!mapa_livre(m, paciente)) {
        printf("ESQUINA DO PACIENTE ALAGADA - nao ha como chegar\n");
    } else {
        printf("PACIENTE ISOLADO (%s) - nenhum caminho sem alagamento | "
               "esquinas visitadas: %ld | %.3f ms\n",
               alg->descricao, res->visitados, t1 - t0);
    }
    return 1;
}

static int esta_na_rota(const ResultadoBusca *res, int id) {
    for (int i = 0; i < res->tamanho; i++) {
        if (res->rota[i] == id) {
            return 1;
        }
    }
    return 0;
}

static void desenhar(const Mapa *m, const ResultadoBusca *res, int base, int paciente,
                     int sem_mapa) {
    if (sem_mapa) {
        return;
    }
    if (m->colunas > MAX_COLUNAS_DESENHO) {
        printf("(mapa com %d colunas: desenho omitido)\n", m->colunas);
        return;
    }
    printf("\n");
    mapa_desenhar(m, res->rota, res->tamanho, base, paciente, stdout);
    printf("\nLegenda: B base | P paciente | * rota | # alagado | . livre\n");
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        uso(argv[0]);
        return argc < 2 ? 1 : 0;
    }

    const char *arq_mapa = argv[1];
    const char *txt_base = NULL, *txt_paciente = NULL, *txt_algo = "bfs";
    const char *txt_alagar[MAX_ALAGAMENTOS];
    int qtd_alagar = 0;
    int sem_mapa = 0;

    for (int i = 2; i < argc; i++) {
        int tem_valor = i + 1 < argc;
        if (strcmp(argv[i], "--base") == 0 && tem_valor) {
            txt_base = argv[++i];
        } else if (strcmp(argv[i], "--paciente") == 0 && tem_valor) {
            txt_paciente = argv[++i];
        } else if (strcmp(argv[i], "--algo") == 0 && tem_valor) {
            txt_algo = argv[++i];
        } else if (strcmp(argv[i], "--alagar") == 0 && tem_valor) {
            if (qtd_alagar == MAX_ALAGAMENTOS) {
                fprintf(stderr, "Erro: no maximo %d alagamentos\n", MAX_ALAGAMENTOS);
                return 1;
            }
            txt_alagar[qtd_alagar++] = argv[++i];
        } else if (strcmp(argv[i], "--sem-mapa") == 0) {
            sem_mapa = 1;
        } else {
            fprintf(stderr, "Erro: argumento '%s' desconhecido ou sem valor\n\n", argv[i]);
            uso(argv[0]);
            return 1;
        }
    }

    if (!txt_base || !txt_paciente) {
        fprintf(stderr, "Erro: --base e --paciente sao obrigatorios\n\n");
        uso(argv[0]);
        return 1;
    }

    const Algoritmo *alg = achar_algoritmo(txt_algo);
    if (!alg) {
        fprintf(stderr, "Erro: algoritmo '%s' desconhecido\n\n", txt_algo);
        uso(argv[0]);
        return 1;
    }

    Mapa *m = mapa_carregar(arq_mapa);
    if (!m) {
        return 1;
    }

    int base, paciente;
    if (!ler_coordenada(m, txt_base, "--base", &base) ||
        !ler_coordenada(m, txt_paciente, "--paciente", &paciente)) {
        mapa_liberar(m);
        return 1;
    }

    /* valida todos os alagamentos antes de calcular qualquer coisa */
    int alagar[MAX_ALAGAMENTOS];
    for (int k = 0; k < qtd_alagar; k++) {
        if (!ler_coordenada(m, txt_alagar[k], "--alagar", &alagar[k])) {
            mapa_liberar(m);
            return 1;
        }
    }

    printf("Mapa %s: %dx%d (%d esquinas) | base (%d,%d) -> paciente (%d,%d)\n",
           arq_mapa, m->linhas, m->colunas, mapa_total(m),
           mapa_linha(m, base), mapa_coluna(m, base),
           mapa_linha(m, paciente), mapa_coluna(m, paciente));

    ResultadoBusca res;
    if (!calcular(m, alg, base, paciente, &res)) {
        mapa_liberar(m);
        return 1;
    }

    /* replanejamento: um alagamento por vez, como se chegassem durante o trajeto */
    for (int k = 0; k < qtd_alagar && res.encontrada; k++) {
        int id = alagar[k];
        printf("\nNovo alagamento em (%d,%d) - ", mapa_linha(m, id), mapa_coluna(m, id));

        if (!mapa_livre(m, id)) {
            printf("esquina ja estava alagada, nada muda\n");
            continue;
        }
        mapa_alagar(m, id);

        if (!esta_na_rota(&res, id)) {
            printf("fora da rota atual, rota mantida (sem recalcular)\n");
            continue;
        }
        printf("bloqueia a rota atual, recalculando...\n");
        busca_liberar(&res);
        if (!calcular(m, alg, base, paciente, &res)) {
            mapa_liberar(m);
            return 1;
        }
    }

    desenhar(m, &res, base, paciente, sem_mapa);

    int codigo = res.encontrada ? 0 : 2;   /* 2 = sem rota, util em scripts */
    busca_liberar(&res);
    mapa_liberar(m);
    return codigo;
}