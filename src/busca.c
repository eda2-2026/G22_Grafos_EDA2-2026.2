#include "busca.h"
#include "fila.h"

#include <stdlib.h>

/* ======================= Utilitários comuns ======================= */

static void resultado_zerar(ResultadoBusca *res) {
    res->encontrada = 0;
    res->rota = NULL;
    res->tamanho = 0;
    res->visitados = 0;
}

/*
 * Checagens que todas as buscas fazem antes de começar.
 * Devolve: -1 entrada inválida, 0 já resolvido (res preenchido), 1 seguir.
 */
static int preparar(const Mapa *m, int base, int paciente, ResultadoBusca *res) {
    if (!m || !res) {
        return -1;
    }
    resultado_zerar(res);
    int total = mapa_total(m);
    if (base < 0 || base >= total || paciente < 0 || paciente >= total) {
        return -1;
    }
    if (!mapa_livre(m, base) || !mapa_livre(m, paciente)) {
        return 0;                       /* não há rota, mas não é erro */
    }
    if (base == paciente) {
        res->rota = malloc(sizeof(int));
        if (!res->rota) {
            return -1;
        }
        res->rota[0] = base;
        res->tamanho = 1;
        res->encontrada = 1;
        res->visitados = 1;
        return 0;
    }
    return 1;
}

int busca_reconstruir_rota(const int *pai, int total, int origem, int destino,
                           ResultadoBusca *res) {
    /* 1ª passada: conta as esquinas (com limite, para não travar se pai[] estiver errado) */
    int tam = 1;
    int atual = destino;
    while (atual != origem) {
        if (atual < 0 || atual >= total || tam > total) {
            return 0;
        }
        atual = pai[atual];
        tam++;
    }

    int *rota = malloc((size_t)tam * sizeof(int));
    if (!rota) {
        return 0;
    }
    /* 2ª passada: preenche de trás para frente, para a rota sair base -> paciente */
    atual = destino;
    for (int i = tam - 1; i >= 0; i--) {
        rota[i] = atual;
        atual = pai[atual];
    }

    res->rota = rota;
    res->tamanho = tam;
    res->encontrada = 1;
    return 1;
}

void busca_liberar(ResultadoBusca *res) {
    if (!res) {
        return;
    }
    free(res->rota);
    resultado_zerar(res);
}

/* ======================= BFS ======================= */

int busca_bfs(const Mapa *m, int base, int paciente, ResultadoBusca *res) {
    int estado = preparar(m, base, paciente, res);
    if (estado <= 0) {
        return estado == 0;
    }

    int total = mapa_total(m);
    unsigned char *visitado = calloc((size_t)total, 1);
    int *pai = malloc((size_t)total * sizeof(int));
    Fila *fila = fila_criar(total);
    if (!visitado || !pai || !fila) {
        free(visitado);
        free(pai);
        fila_liberar(fila);
        return 0;
    }

    visitado[base] = 1;
    pai[base] = -1;
    res->visitados = 1;
    fila_enfileirar(fila, base);

    int achou = 0;
    int u;
    int viz[4];
    while (!achou && fila_desenfileirar(fila, &u)) {
        int n = mapa_vizinhos(m, u, viz);
        for (int i = 0; i < n; i++) {
            int v = viz[i];
            if (visitado[v]) {
                continue;
            }
            visitado[v] = 1;
            pai[v] = u;
            res->visitados++;
            if (v == paciente) {         /* parar ao descobrir: já é a menor distância */
                achou = 1;
                break;
            }
            fila_enfileirar(fila, v);    /* nunca enche: cada esquina entra uma vez */
        }
    }

    int ok = 1;
    if (achou) {
        ok = busca_reconstruir_rota(pai, total, base, paciente, res);
    }

    free(visitado);
    free(pai);
    fila_liberar(fila);
    return ok;
}

/* ======================= BFS bidirecional ======================= */

/*
 * Cada lado guarda a distância até o seu ponto de partida (-1 = não visitado)
 * e o pai na sua própria árvore de BFS.
 *   lado "ida"   (a partir da base):     pai aponta em direção à base
 *   lado "volta" (a partir do paciente): pai aponta em direção ao paciente
 */
typedef struct {
    int *dist;
    int *pai;
    Fila *fila;
} Lado;

static int lado_criar(Lado *l, int total, int inicio) {
    l->dist = malloc((size_t)total * sizeof(int));
    l->pai = malloc((size_t)total * sizeof(int));
    l->fila = fila_criar(total);
    if (!l->dist || !l->pai || !l->fila) {
        return 0;
    }
    for (int i = 0; i < total; i++) {
        l->dist[i] = -1;
    }
    l->dist[inicio] = 0;
    l->pai[inicio] = -1;
    fila_enfileirar(l->fila, inicio);
    return 1;
}

static void lado_liberar(Lado *l) {
    free(l->dist);
    free(l->pai);
    fila_liberar(l->fila);
}

/*
 * Expande UMA camada inteira do lado `ativo`. Se algum vizinho já foi
 * visitado pelo `outro` lado, é um ponto de encontro: guarda o de menor
 * custo total (dist ativo + 1 + dist outro). Terminar a camada inteira antes
 * de parar é o que garante que a rota seja a menor.
 * Devolve 1 se houve encontro nesta camada.
 */
static int expandir_camada(const Mapa *m, Lado *ativo, const Lado *outro,
                           long *visitados, int *melhor_custo,
                           int *encontro_u, int *encontro_v) {
    int viz[4];
    int qtd = fila_tamanho(ativo->fila);   /* só a camada atual */
    int houve = 0;

    for (int k = 0; k < qtd; k++) {
        int u;
        fila_desenfileirar(ativo->fila, &u);
        int n = mapa_vizinhos(m, u, viz);
        for (int i = 0; i < n; i++) {
            int v = viz[i];
            if (outro->dist[v] >= 0) {
                int custo = ativo->dist[u] + 1 + outro->dist[v];
                if (*melhor_custo < 0 || custo < *melhor_custo) {
                    *melhor_custo = custo;
                    *encontro_u = u;
                    *encontro_v = v;
                }
                houve = 1;
                continue;
            }
            if (ativo->dist[v] >= 0) {
                continue;
            }
            ativo->dist[v] = ativo->dist[u] + 1;
            ativo->pai[v] = u;
            (*visitados)++;
            fila_enfileirar(ativo->fila, v);
        }
    }
    return houve;
}

int busca_bfs_bidirecional(const Mapa *m, int base, int paciente, ResultadoBusca *res) {
    int estado = preparar(m, base, paciente, res);
    if (estado <= 0) {
        return estado == 0;
    }

    int total = mapa_total(m);
    Lado ida = {0}, volta = {0};
    if (!lado_criar(&ida, total, base) || !lado_criar(&volta, total, paciente)) {
        lado_liberar(&ida);
        lado_liberar(&volta);
        return 0;
    }
    res->visitados = 2;   /* base e paciente */

    int melhor_custo = -1;
    int u_encontro = -1, v_encontro = -1;
    int ida_ativa = 0;    /* 1 se o encontro saiu de uma camada da ida */

    /* Se uma das filas esvaziar sem encontro, o paciente está isolado */
    while (!fila_vazia(ida.fila) && !fila_vazia(volta.fila)) {
        if (fila_tamanho(ida.fila) <= fila_tamanho(volta.fila)) {
            if (expandir_camada(m, &ida, &volta, &res->visitados,
                                &melhor_custo, &u_encontro, &v_encontro)) {
                ida_ativa = 1;
                break;
            }
        } else {
            if (expandir_camada(m, &volta, &ida, &res->visitados,
                                &melhor_custo, &u_encontro, &v_encontro)) {
                ida_ativa = 0;
                break;
            }
        }
    }

    int ok = 1;
    if (melhor_custo >= 0) {
        /* x = esquina do lado da ida, y = esquina do lado da volta, x-y vizinhas */
        int x = ida_ativa ? u_encontro : v_encontro;
        int y = ida_ativa ? v_encontro : u_encontro;

        /* metade 1: base -> x, pelos pais da ida */
        ok = busca_reconstruir_rota(ida.pai, total, base, x, res);
        if (ok) {
            /* metade 2: y -> paciente, seguindo os pais da volta */
            int tam_ida = res->tamanho;
            int tam_volta = volta.dist[y] + 1;
            int *rota = realloc(res->rota, (size_t)(tam_ida + tam_volta) * sizeof(int));
            if (!rota) {
                ok = 0;
            } else {
                int atual = y;
                for (int i = 0; i < tam_volta; i++) {
                    rota[tam_ida + i] = atual;
                    atual = volta.pai[atual];
                }
                res->rota = rota;
                res->tamanho = tam_ida + tam_volta;
            }
        }
        if (!ok) {
            busca_liberar(res);
        }
    }

    lado_liberar(&ida);
    lado_liberar(&volta);
    return ok;
}