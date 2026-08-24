#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/syscall.h>
// função para obter o TID do nível do Sistema Operacional (Kernel Space) e do nível de usuário (User Space)
void* Função_threads(void* arg) { 
    // Obtém o TID do nível de usuário (User Space) 
    pthread_t ptid = pthread_self();
    
    // Obtém o TID do nível do Sistema Operacional (Kernel Space) usando syscall(SYS_gettid)
    pid_t ktid = syscall(SYS_gettid);

    // Imprime os valores com %lu (unsigned long) como pedido na questão 
    printf("Sou a thread com TID User: %lu e TID Kernel: %lu\n", (unsigned long)ptid, (unsigned long)ktid);
    
    return NULL;
}

int main() {
    int n;
    
    printf("Digite o numero de threads (N) a serem criadas: ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        printf("Entrada invalida. Digite um numero inteiro positivo.\n");
        return 1;
    }

    // Alocando memória para o vetor de identificadores das threads
    pthread_t* threads = (pthread_t*)malloc(n * sizeof(pthread_t));
    if (threads == NULL) {
        printf("Erro de alocacao de memoria.\n");
        return 1;
    }

    // Criando as N threads
    for (int i = 0; i < n; i++) {
        if (pthread_create(&threads[i], NULL, Função_threads, NULL) != 0) {
            printf("Erro ao criar a thread %d\n", i);
        }
    }

    // Aguardando todas as threads terminarem a execução (Join)
    for (int i = 0; i < n; i++) {
        pthread_join(threads[i], NULL);
    }

    free(threads); //Liberar memória alocada para os threads
    
    return 0;
}