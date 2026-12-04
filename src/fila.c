#include "fila.h"

#include <stdlib.h>

Fila *fila_criar(int capacidade) {
    if (capacidade <= 0) {
        return NULL;
    }
    Fila *f = malloc(sizeof(Fila));
    if (!f) {
        return NULL;
    }
    f->dados = malloc((size_t)capacidade * sizeof(int));
    if (!f->dados) {
        free(f);
        return NULL;
    }
    f->capacidade = capacidade;
    f->inicio = 0;
    f->fim = 0;
    return f;
}

void fila_liberar(Fila *f) {
    if (!f) {
        return;
    }
    free(f->dados);
    free(f);
}

int fila_vazia(const Fila *f) {
    return f->inicio == f->fim;
}

int fila_tamanho(const Fila *f) {
    return f->fim - f->inicio;
}

int fila_enfileirar(Fila *f, int valor) {
    if (f->fim >= f->capacidade) {
        return 0;
    }
    f->dados[f->fim++] = valor;
    return 1;
}

int fila_desenfileirar(Fila *f, int *valor) {
    if (fila_vazia(f)) {
        return 0;
    }
    *valor = f->dados[f->inicio++];
    return 1;
}