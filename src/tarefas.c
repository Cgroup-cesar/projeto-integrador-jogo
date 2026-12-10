// tarefas.c — dividir um trabalho de carregamento entre os núcleos (ver tarefas.h).
// pthreads no Linux e no macOS; a API do próprio Windows no Windows (nenhuma biblioteca a mais).
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L // sysconf e pthreads com -std=c99
#endif
#include "tarefas.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif

#define MAX_TAREFAS 32 // threads no máximo (além disso o ganho some e só sobra custo)

typedef struct {
    void (*faixa)(void *, int, int);
    void *contexto;
    int inicio, fim;
} Pedaco;

#ifdef _WIN32
static DWORD WINAPI roda(LPVOID p) {
    const Pedaco *k = (const Pedaco *)p;
    k->faixa(k->contexto, k->inicio, k->fim);
    return 0;
}

static int nucleos(void) {
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (int)info.dwNumberOfProcessors;
}
#else
static void *roda(void *p) {
    const Pedaco *k = (const Pedaco *)p;
    k->faixa(k->contexto, k->inicio, k->fim);
    return NULL;
}

static int nucleos(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : 1;
}
#endif

void tarefas_em_faixas(void (*faixa)(void *contexto, int inicio, int fim), void *contexto, int total) {
    int n = nucleos();
    if (n > MAX_TAREFAS) n = MAX_TAREFAS;
    if (n > total) n = total;
    if (n <= 1) {
        faixa(contexto, 0, total);
        return;
    }
    Pedaco pedaco[MAX_TAREFAS];
    for (int i = 0; i < n; i++) // padrão MAP: cada thread → a faixa contínua dela
        pedaco[i] = (Pedaco){faixa, contexto, (int)((long)total * i / n), (int)((long)total * (i + 1) / n)};
#ifdef _WIN32
    HANDLE thread[MAX_TAREFAS] = {0};
#else
    pthread_t thread[MAX_TAREFAS];
    int criada[MAX_TAREFAS] = {0};
#endif
    // a primeira faixa fica com quem chamou; as outras vão para threads (se uma não abrir, roda aqui mesmo)
    for (int i = 1; i < n; i++) { // laço de criação das threads (não é map/filter/fold)
#ifdef _WIN32
        thread[i] = CreateThread(NULL, 0, roda, &pedaco[i], 0, NULL);
        if (thread[i] == NULL) roda(&pedaco[i]);
#else
        criada[i] = pthread_create(&thread[i], NULL, roda, &pedaco[i]) == 0;
        if (!criada[i]) roda(&pedaco[i]);
#endif
    }
    roda(&pedaco[0]);
    for (int i = 1; i < n; i++) { // laço de espera: cada thread termina a sua faixa
#ifdef _WIN32
        if (thread[i] != NULL) {
            WaitForSingleObject(thread[i], INFINITE);
            CloseHandle(thread[i]);
        }
#else
        if (criada[i]) pthread_join(thread[i], NULL);
#endif
    }
}
