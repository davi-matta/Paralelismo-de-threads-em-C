#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdbool.h>

#define TAM_VETOR 100000

int vetor_seq[TAM_VETOR];
int vetor_par[TAM_VETOR];
int tamanho_seq = TAM_VETOR;
int tamanho_par = TAM_VETOR;

int indice_pares = TAM_VETOR - 1;
int indice_mult5 = TAM_VETOR - 1;

sem_t semaforo;

long long calcula_tempo(struct timespec inicio, struct timespec fim) {
    return (fim.tv_sec - inicio.tv_sec) * 1000000000LL + (fim.tv_nsec - inicio.tv_nsec);
}

// VALIDADOR SEQUENCIAL 
void limpa_vetor_sequencial() {
    for (int i = tamanho_seq - 1; i >= 0; i--) {
        if (vetor_seq[i] % 2 == 0 || vetor_seq[i] % 5 == 0) {
            for (int j = i; j < tamanho_seq - 1; j++) {
                vetor_seq[j] = vetor_seq[j+1];
            }
            tamanho_seq--;
        }
    }
}

void* remove_numeros(void* arg) {
    int tipo = *(int*)arg; 

    while (1) {
        sem_wait(&semaforo); // Tranca a secao critica

        int* meu_indice = (tipo == 1) ? &indice_pares : &indice_mult5;
        int* outro_indice = (tipo == 1) ? &indice_mult5 : &indice_pares;

        // Protecao caso o vetor tenha diminuido muito
        if (*meu_indice >= tamanho_par) {
            *meu_indice = tamanho_par - 1;
        }

        if (*meu_indice < 0) {
            sem_post(&semaforo); // Libera e vai embora
            break;
        }

        int valor = vetor_par[*meu_indice];
        bool remover = false;

        if (tipo == 1 && valor % 2 == 0) remover = true;
        if (tipo == 2 && valor % 5 == 0) remover = true;

        if (remover) {
            // Gera overhead
            for (int j = *meu_indice; j < tamanho_par - 1; j++) {
                vetor_par[j] = vetor_par[j+1];
            }
            tamanho_par--;

            // Ajusta o vizinho se o elemento dele escorregou pra esquerda
            if (*outro_indice >= *meu_indice) {
                (*outro_indice)--;
            }
        }

        (*meu_indice)--; 

        sem_post(&semaforo); // Destranca a porta
    }
    return NULL;
}

bool verifica_resultado() {
    if (tamanho_seq != tamanho_par) {
        printf("ERRO: Tamanho diferente! Seq: %d | Threads: %d\n", tamanho_seq, tamanho_par);
        return false;
    }
    for (int i = 0; i < tamanho_seq; i++) {
        if (vetor_seq[i] != vetor_par[i]) {
            printf("ERRO: Valores divergem no indice %d (Seq: %d | Thr: %d)\n", i, vetor_seq[i], vetor_par[i]);
            return false;
        }
    }
    return true;
}

int main() {
    srand(time(NULL)); // Semente muda a cada execucao 
    
    for (int i = 0; i < TAM_VETOR; i++) {
        int numero_aleatorio = (rand() % 100) + 1;
        vetor_seq[i] = numero_aleatorio;
        vetor_par[i] = numero_aleatorio;
    }

    sem_init(&semaforo, 0, 1);
    struct timespec tempo_inicio, tempo_fim;
    long long duracao_seq, duracao_par;

    // SEQUENCIAL 
    clock_gettime(CLOCK_MONOTONIC, &tempo_inicio);
    limpa_vetor_sequencial();
    clock_gettime(CLOCK_MONOTONIC, &tempo_fim);
    duracao_seq = calcula_tempo(tempo_inicio, tempo_fim);

    // PARALELO COM THREADS 
    int id1 = 1; 
    int id2 = 2; 
    pthread_t t1, t2;

    clock_gettime(CLOCK_MONOTONIC, &tempo_inicio);
    
    pthread_create(&t1, NULL, remove_numeros, &id1);
    pthread_create(&t2, NULL, remove_numeros, &id2);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    
    clock_gettime(CLOCK_MONOTONIC, &tempo_fim);
    duracao_par = calcula_tempo(tempo_inicio, tempo_fim);

    // RESULTADOS 
    printf("--- RESULTADOS ---\n"); // 
    printf("Tamanho Final do Vetor: %d elementos\n", tamanho_par);
    
    if (verifica_resultado()) {
        printf("[OK] A remocao paralela manteve a ordem e bateu com o sequencial.\n\n"); // Validacao do resultado de forma clara
    } else {
        printf("[FALHA] Alguma condicao de corrida ocorreu.\n\n");
    }

    printf("Tempo Sequencial: %12lld ns\n", duracao_seq);
    printf("Tempo Paralelo:   %12lld ns\n", duracao_par);

    sem_destroy(&semaforo);
    return 0;
}