// tarefas.h — dividir um trabalho de carregamento entre os núcleos da CPU.
//
// Só para o carregamento (nunca para a lógica ou a IA, que precisam ser determinísticas no smoke e nos
// testes). Cada faixa precisa ser independente das outras: com a mesma função pura em cada item, o
// resultado é exatamente o mesmo de rodar tudo numa thread só, só mais rápido.
// Não inclui raylib.h: no Windows, este módulo usa windows.h, que briga com os nomes da raylib.
#ifndef TAREFAS_H
#define TAREFAS_H

// Roda faixa(contexto, inicio, fim) em pedaços que cobrem [0, total), em paralelo, e volta quando todos
// terminaram. Se não der para abrir threads, roda tudo na thread de quem chamou (o resultado não muda).
void tarefas_em_faixas(void (*faixa)(void *contexto, int inicio, int fim), void *contexto, int total);

#endif
