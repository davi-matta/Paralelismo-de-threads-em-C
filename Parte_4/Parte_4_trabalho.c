#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>
#include <time.h>
#include <stdbool.h>

#define TAM_VETOR 100000
#define NOME_MEMORIA "/memoria_trabalho_p4"

// Estrutura que ficara na Memoria Compartilhada entre os processos
typedef struct {
    int vetor_proc[TAM_VETOR];
    int tamanho_proc;
    int indice_pares;
    int indice_mult5;
    sem_t semaforo;
} MemoriaCompartilhada;

// Variaveis locais do Processo Pai (usadas apenas para validacao)
int vetor_seq[TAM_VETOR];
int tamanho_seq = TAM_VETOR;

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

// FUNCAO DOS PROCESSOS FILHOS
void remove_numeros_processo(MemoriaCompartilhada* mem, int tipo) {
    while (1) {
        sem_wait(&mem->semaforo); // Tranca a secao critica interprocessual

        int* meu_indice = (tipo == 1) ? &mem->indice_pares : &mem->indice_mult5;
        int* outro_indice = (tipo == 1) ? &mem->indice_mult5 : &mem->indice_pares;

        // Protecao caso o vetor tenha diminuido muito
        if (*meu_indice >= mem->tamanho_proc) {
            *meu_indice = mem->tamanho_proc - 1;
        }

        if (*meu_indice < 0) {
            sem_post(&mem->semaforo); // Libera e vai embora
            break;
        }

        int valor = mem->vetor_proc[*meu_indice];
        bool remover = false;

        if (tipo == 1 && valor % 2 == 0) remover = true;
        if (tipo == 2 && valor % 5 == 0) remover = true;

        if (remover) {
            // Gera overhead
            for (int j = *meu_indice; j < mem->tamanho_proc - 1; j++) {
                mem->vetor_proc[j] = mem->vetor_proc[j+1];
            }
            mem->tamanho_proc--;

            // Ajusta o vizinho se o elemento dele escorregou pra esquerda
            if (*outro_indice >= *meu_indice) {
                (*outro_indice)--;
            }
        }

        (*meu_indice)--; 

        sem_post(&mem->semaforo); // Destranca a porta
    }
}

bool verifica_resultado(MemoriaCompartilhada* mem) {
    if (tamanho_seq != mem->tamanho_proc) {
        printf("ERRO: Tamanho diferente! Seq: %d | Proc: %d\n", tamanho_seq, mem->tamanho_proc);
        return false;
    }
    for (int i = 0; i < tamanho_seq; i++) {
        if (vetor_seq[i] != mem->vetor_proc[i]) {
            printf("ERRO: Valores divergem no indice %d (Seq: %d | Proc: %d)\n", i, vetor_seq[i], mem->vetor_proc[i]);
            return false;
        }
    }
    return true;
}

int main() {
    srand(time(NULL)); 
    
    // CONFIGURANDO A MEMORIA COMPARTILHADA POSIX
    shm_unlink(NOME_MEMORIA); // Remove lixo de execucoes anteriores

    int fd = shm_open(NOME_MEMORIA, O_CREAT | O_RDWR, 0666);
    if (fd == -1) {
        perror("Erro ao abrir a memoria compartilhada");
        return 1;
    }

    if (ftruncate(fd, sizeof(MemoriaCompartilhada)) == -1) {
        perror("Erro ao dimensionar a memoria");
        return 1;
    }

    MemoriaCompartilhada* mem = mmap(NULL, sizeof(MemoriaCompartilhada), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) {
        perror("Erro no mapeamento");
        return 1;
    }

    // Inicializando variaveis
    mem->tamanho_proc = TAM_VETOR;
    mem->indice_pares = TAM_VETOR - 1;
    mem->indice_mult5 = TAM_VETOR - 1;

    for (int i = 0; i < TAM_VETOR; i++) {
        int numero_aleatorio = (rand() % 100) + 1;
        vetor_seq[i] = numero_aleatorio;
        mem->vetor_proc[i] = numero_aleatorio;
    }

    // pshared = 1 faz o semaforo funcionar entre Processos diferentes
    sem_init(&mem->semaforo, 1, 1);

    struct timespec tempo_inicio, tempo_fim;
    long long duracao_seq, duracao_proc;

    // SEQUENCIAL 
    clock_gettime(CLOCK_MONOTONIC, &tempo_inicio);
    limpa_vetor_sequencial();
    clock_gettime(CLOCK_MONOTONIC, &tempo_fim);
    duracao_seq = calcula_tempo(tempo_inicio, tempo_fim);

    //  PARALELO COM PROCESSOS (FORK)
    clock_gettime(CLOCK_MONOTONIC, &tempo_inicio);

    pid_t filho1 = fork();
    if (filho1 == 0) {
        remove_numeros_processo(mem, 1); 
        exit(0);
    }

    pid_t filho2 = fork();
    if (filho2 == 0) {
        remove_numeros_processo(mem, 2); 
        exit(0);
    }

    // Pai aguarda os filhos
    waitpid(filho1, NULL, 0);
    waitpid(filho2, NULL, 0);

    clock_gettime(CLOCK_MONOTONIC, &tempo_fim);
    duracao_proc = calcula_tempo(tempo_inicio, tempo_fim);

    // RESULTADOS 
    printf("--- RESULTADOS ---\n"); // Copiei e colei a base do codigo dos resultados da parte 3
    printf("Tamanho Final do Vetor: %d elementos\n", mem->tamanho_proc);
    
    if (verifica_resultado(mem)) {
        printf("[OK] A remocao interprocessual manteve a ordem e bateu com o sequencial.\n\n");
    } else {
        printf("[FALHA] Alguma condicao de corrida ocorreu.\n\n"); 
    }

    printf("Tempo Sequencial: %12lld ns\n", duracao_seq);
    printf("Tempo Processos:  %12lld ns\n", duracao_proc);

    // Desligando e limpando a memoria compartilhada
    sem_destroy(&mem->semaforo);
    munmap(mem, sizeof(MemoriaCompartilhada));
    shm_unlink(NOME_MEMORIA); 

    return 0;
}