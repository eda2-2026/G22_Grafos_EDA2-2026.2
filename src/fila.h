#ifndef FILA_H
#define FILA_H

/*
 * Fila FIFO de inteiros (ids de esquinas) em vetor de tamanho fixo.
 *
 * Nas buscas, cada esquina entra na fila no máximo uma vez (é marcada
 * ao entrar), então capacidade = número de esquinas (V) basta e a fila
 * nunca precisa "dar a volta": inicio e fim só andam para frente.
 *
 * Todas as operações são O(1).
 */

typedef struct {
    int *dados;
    int capacidade;
    int inicio;   /* próximo a sair */
    int fim;      /* próxima posição livre */
} Fila;

/* Cria uma fila vazia com espaço para `capacidade` elementos. NULL se falhar. */
Fila *fila_criar(int capacidade);

void fila_liberar(Fila *f);

int fila_vazia(const Fila *f);

/* Quantos elementos estão na fila agora (o tamanho da fronteira da BFS). */
int fila_tamanho(const Fila *f);

/* Devolve 1 se enfileirou, 0 se a fila está cheia. */
int fila_enfileirar(Fila *f, int valor);

/* Devolve 1 e escreve em *valor se havia elemento, 0 se a fila está vazia. */
int fila_desenfileirar(Fila *f, int *valor);

#endif