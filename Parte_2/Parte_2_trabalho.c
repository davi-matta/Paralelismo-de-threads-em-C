#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define TAMANHO 500
#define QTD_THREADS 4

// Matrizes globais para o programa nao estourar a memoria do sistema
int matriz_A[TAMANHO][TAMANHO];
int matriz_B[TAMANHO][TAMANHO];
int matriz_sequencial[TAMANHO][TAMANHO]; 
int matriz_paralela[TAMANHO][TAMANHO]; 

typedef struct {
    int linha_inicio;
    int linha_fim;
} Parametros;

void* calcula_soma(void* arg) {
    Parametros* p = (Parametros*)arg;
    
    // Cada thread soma so o seu pedaco de linhas
    for (int i = p->linha_inicio; i < p->linha_fim; i++) {
        for (int j = 0; j < TAMANHO; j++) {
            matriz_paralela[i][j] = matriz_A[i][j] + matriz_B[i][j];
        }
    }
    pthread_exit(NULL);
}

long long calcula_tempo(struct timespec inicio, struct timespec fim) {
    return (fim.tv_sec - inicio.tv_sec) * 1000000000LL + (fim.tv_nsec - inicio.tv_nsec);
}

int main() {
    // Preenchendo as matrizes com valores de teste
    for (int i = 0; i < TAMANHO; i++) {
        for (int j = 0; j < TAMANHO; j++) {
            matriz_A[i][j] = i + j;
            matriz_B[i][j] = i * 2;
        }
    }

    struct timespec tempo_inicio, tempo_fim;
    long long duracao_seq, duracao_par;

    // SOMA SEQUENCIAL 
    clock_gettime(CLOCK_MONOTONIC, &tempo_inicio);
    for (int i = 0; i < TAMANHO; i++) {
        for (int j = 0; j < TAMANHO; j++) {
            matriz_sequencial[i][j] = matriz_A[i][j] + matriz_B[i][j];
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &tempo_fim);
    duracao_seq = calcula_tempo(tempo_inicio, tempo_fim);

    // SOMA PARALELA (Com Threads)
    pthread_t threads[QTD_THREADS];
    Parametros p_threads[QTD_THREADS];
    int linhas_por_thread = TAMANHO / QTD_THREADS;

    clock_gettime(CLOCK_MONOTONIC, &tempo_inicio);
    
    for (int i = 0; i < QTD_THREADS; i++) {
        p_threads[i].linha_inicio = i * linhas_por_thread;
        // O ternario garante que a ultima thread pega o resto se a divisao nao for exata
        p_threads[i].linha_fim = (i == QTD_THREADS - 1) ? TAMANHO : (i + 1) * linhas_por_thread;
        
        pthread_create(&threads[i], NULL, calcula_soma, (void*)&p_threads[i]);
    }

    // Espera todo mundo terminar
    for (int i = 0; i < QTD_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &tempo_fim);
    duracao_par = calcula_tempo(tempo_inicio, tempo_fim);

    // Resultados finais
    printf("--- Comparativo de Desempenho (%dx%d) ---\n", TAMANHO, TAMANHO);
    printf("Tempo Sequencial: %12lld ns\n", duracao_seq);
    printf("Tempo Paralelo:   %12lld ns\n", duracao_par);

    return 0;
}