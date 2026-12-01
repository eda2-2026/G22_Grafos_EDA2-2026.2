#ifndef MAPA_H
#define MAPA_H

/*
 * Mapa da cidade como grafo implícito em grade.
 *
 * Cada célula (l, c) é uma esquina (vértice) com id = l * colunas + c.
 * As arestas são as até 4 vizinhas (cima, baixo, esquerda, direita)
 * que não estão alagadas. Uma esquina alagada perde todas as arestas.
 *
 * O grafo não guarda lista de adjacência: os vizinhos são calculados na
 * hora por mapa_vizinhos(). Memória O(V), com 1 byte por esquina.
 *
 * Formato do arquivo de mapa (texto):
 *
 *     L C          <- primeira linha: número de linhas e de colunas
 *     ..#.....     <- L linhas com C caracteres cada
 *     .....#..        '.' = rua livre, '#' = esquina alagada
 *
 * Linhas em branco no fim do arquivo e '\r' (arquivos do Windows) são ignorados.
 */

#include <stdio.h>

#define MAPA_LIVRE   '.'
#define MAPA_ALAGADO '#'

/* Caracteres usados só no desenho (nunca no arquivo) */
#define MAPA_ROTA     '*'
#define MAPA_BASE     'B'
#define MAPA_PACIENTE 'P'

typedef struct {
    int linhas;
    int colunas;
    unsigned char *alagado;   /* 1 = bloqueada, 0 = livre; tamanho linhas*colunas */
} Mapa;

/* ---------------- Criação e liberação ---------------- */

/* Cria um mapa linhas x colunas com todas as esquinas livres. NULL se falhar. */
Mapa *mapa_criar(int linhas, int colunas);

void mapa_liberar(Mapa *m);

/* Lê um mapa no formato descrito acima. NULL (e mensagem em stderr) se falhar. */
Mapa *mapa_carregar(const char *caminho);

/* Grava o mapa no mesmo formato. Devolve 1 se deu certo, 0 se não. */
int mapa_salvar(const Mapa *m, FILE *saida);

/* ---------------- Ids e coordenadas ---------------- */

int mapa_total(const Mapa *m);                  /* número de esquinas (V) */
int mapa_id(const Mapa *m, int linha, int coluna);
int mapa_linha(const Mapa *m, int id);
int mapa_coluna(const Mapa *m, int id);
int mapa_dentro(const Mapa *m, int linha, int coluna);

/* ---------------- Alagamentos ---------------- */

int mapa_livre(const Mapa *m, int id);          /* 1 se a esquina existe e não está alagada */
void mapa_alagar(Mapa *m, int id);
void mapa_liberar_esquina(Mapa *m, int id);

/* ---------------- Grafo ---------------- */

/*
 * Escreve em out[] os ids das esquinas vizinhas livres de v, sempre na
 * ordem cima, baixo, esquerda, direita. Devolve quantas achou (0 a 4).
 * Se v estiver alagada ou fora do mapa, devolve 0.
 */
int mapa_vizinhos(const Mapa *m, int v, int out[4]);

/* ---------------- Desenho ---------------- */

/*
 * Desenha o mapa em ASCII. rota pode ser NULL (tam_rota = 0).
 * base e paciente podem ser -1 para não marcar.
 * Prioridade do desenho: B e P > rota (*) > alagado (#) > livre (.)
 */
void mapa_desenhar(const Mapa *m, const int *rota, int tam_rota,
                   int base, int paciente, FILE *saida);

#endif
