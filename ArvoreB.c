//contexto: tentar catalogar produtos do jogo de cartas magic, para isso seria necessario tentar ter informacoes basicas de cada item
//as informacoes seriam por ex nome, cor, custo e tipo
//dentro da pasta compactada existem alguns prints de testes que eu fiz para executar o programa

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

// estruturas
typedef struct Carta {
    int id;              // identificador da carta (chave)
    char nome[50];       // nome da carta
    char cor[20];        // cor da carta
    int custo;           // custo de mana
    char tipo[30];       // tipo da carta (creature, sorcery, instant, enchantment)
} Carta;

typedef struct NoArvoreB {
    Carta *cartas;                  // vetor de cartas
    int t;                          // grau monimo da arvore
    struct NoArvoreB **filhos;      // ponteiros para os filhos
    int n;                          // numero de chaves no
    bool folha;                     // indica se o no eh folha
} NoArvoreB;

typedef struct ArvoreB {
    NoArvoreB *raiz;
    int t;
} ArvoreB;

// criacao de nos e arvore
NoArvoreB* criarNo(int t, bool folha) {
    NoArvoreB* no = (NoArvoreB*) malloc(sizeof(NoArvoreB));
    no->t = t;
    no->folha = folha;
    no->cartas = (Carta*) malloc((2*t - 1) * sizeof(Carta));
    no->filhos = (NoArvoreB**) malloc((2*t) * sizeof(NoArvoreB*));
    no->n = 0;
    return no;
}

ArvoreB* criarArvore(int t) {
    ArvoreB* arv = (ArvoreB*) malloc(sizeof(ArvoreB));
    arv->t = t;
    arv->raiz = criarNo(t, true);
    return arv;
}

// parte voltada para busca
NoArvoreB* buscar(NoArvoreB* no, int id, int *pos) {
    int i = 0;
    while (i < no->n && id > no->cartas[i].id)
        i++;

    if (i < no->n && no->cartas[i].id == id) {
        if (pos) *pos = i;
        return no;
    }

    if (no->folha)
        return NULL;

    return buscar(no->filhos[i], id, pos);
}

// parte voltada para insercao
void dividirFilho(NoArvoreB* pai, int i, NoArvoreB* filhoCheio) {
    int t = filhoCheio->t;
    NoArvoreB* novoNo = criarNo(t, filhoCheio->folha);
    novoNo->n = t - 1;

    for (int j = 0; j < t-1; j++)
        novoNo->cartas[j] = filhoCheio->cartas[j+t];

    if (!filhoCheio->folha)
        for (int j = 0; j < t; j++)
            novoNo->filhos[j] = filhoCheio->filhos[j+t];

    filhoCheio->n = t - 1;

    for (int j = pai->n; j >= i+1; j--)
        pai->filhos[j+1] = pai->filhos[j];

    pai->filhos[i+1] = novoNo;

    for (int j = pai->n-1; j >= i; j--)
        pai->cartas[j+1] = pai->cartas[j];

    pai->cartas[i] = filhoCheio->cartas[t-1];
    pai->n++;
}

void inserirNaoCheio(NoArvoreB* no, Carta carta) {
    int i = no->n - 1;

    if (no->folha) {
        while (i >= 0 && carta.id < no->cartas[i].id) {
            no->cartas[i+1] = no->cartas[i];
            i--;
        }
        no->cartas[i+1] = carta;
        no->n++;
    } else {
        while (i >= 0 && carta.id < no->cartas[i].id)
            i--;

        if (no->filhos[i+1]->n == 2*no->t - 1) {
            dividirFilho(no, i+1, no->filhos[i+1]);
            if (carta.id > no->cartas[i+1].id)
                i++;
        }
        inserirNaoCheio(no->filhos[i+1], carta);
    }
}

void inserir(ArvoreB* arv, Carta carta) {
    NoArvoreB* r = arv->raiz;

    if (r->n == 2*arv->t - 1) {
        NoArvoreB* s = criarNo(arv->t, false);
        s->filhos[0] = r;
        arv->raiz = s;
        dividirFilho(s, 0, r);
        inserirNaoCheio(s, carta);
    } else {
        inserirNaoCheio(r, carta);
    }
}

// parte voltada para impressao
void imprimirArvore(NoArvoreB* no, int nivel) {
    if (no != NULL) {
        printf("Nível %d: ", nivel);
        for (int i = 0; i < no->n; i++)
            printf("[ID: %d, Nome: %s, Cor: %s] ", no->cartas[i].id, no->cartas[i].nome, no->cartas[i].cor);
        printf("\n");

        if (!no->folha)
            for (int i = 0; i <= no->n; i++)
                imprimirArvore(no->filhos[i], nivel+1);
    }
}

void imprimirOrdenado(NoArvoreB* no) {
    if (no != NULL) {
        int i;
        for (i = 0; i < no->n; i++) {
            if (!no->folha)
                imprimirOrdenado(no->filhos[i]);

            printf("[ID: %d | Nome: %s | Cor: %s | Custo: %d | Tipo: %s]\n",
                   no->cartas[i].id, no->cartas[i].nome, no->cartas[i].cor,
                   no->cartas[i].custo, no->cartas[i].tipo);
        }
        if (!no->folha)
            imprimirOrdenado(no->filhos[i]);
    }
}

// parte voltada para remocao
Carta obterPredecessor(NoArvoreB* no, int idx) {
    NoArvoreB* atual = no->filhos[idx];
    while (!atual->folha)
        atual = atual->filhos[atual->n];
    return atual->cartas[atual->n-1];
}

Carta obterSucessor(NoArvoreB* no, int idx) {
    NoArvoreB* atual = no->filhos[idx+1];
    while (!atual->folha)
        atual = atual->filhos[0];
    return atual->cartas[0];
}

void fundir(NoArvoreB* no, int idx) {
    NoArvoreB* filho = no->filhos[idx];
    NoArvoreB* irmao = no->filhos[idx+1];
    int t = no->t;

    filho->cartas[t-1] = no->cartas[idx];

    for (int i = 0; i < irmao->n; i++)
        filho->cartas[i+t] = irmao->cartas[i];

    if (!filho->folha)
        for (int i = 0; i <= irmao->n; i++)
            filho->filhos[i+t] = irmao->filhos[i];

    for (int i = idx+1; i < no->n; i++)
        no->cartas[i-1] = no->cartas[i];

    for (int i = idx+2; i <= no->n; i++)
        no->filhos[i-1] = no->filhos[i];

    filho->n += irmao->n + 1;
    no->n--;

    free(irmao->cartas);
    free(irmao->filhos);
    free(irmao);
}

void emprestarDoAnterior(NoArvoreB* no, int idx) {
    NoArvoreB* filho = no->filhos[idx];
    NoArvoreB* irmao = no->filhos[idx-1];

    for (int i = filho->n-1; i >= 0; i--)
        filho->cartas[i+1] = filho->cartas[i];

    if (!filho->folha)
        for (int i = filho->n; i >= 0; i--)
            filho->filhos[i+1] = filho->filhos[i];

    filho->cartas[0] = no->cartas[idx-1];
    if (!filho->folha)
        filho->filhos[0] = irmao->filhos[irmao->n];

    no->cartas[idx-1] = irmao->cartas[irmao->n-1];

    filho->n++;
    irmao->n--;
}

void emprestarDoProximo(NoArvoreB* no, int idx) {
    NoArvoreB* filho = no->filhos[idx];
    NoArvoreB* irmao = no->filhos[idx+1];

    filho->cartas[filho->n] = no->cartas[idx];
    if (!filho->folha)
        filho->filhos[filho->n+1] = irmao->filhos[0];

    no->cartas[idx] = irmao->cartas[0];

    for (int i = 1; i < irmao->n; i++)
        irmao->cartas[i-1] = irmao->cartas[i];

    if (!irmao->folha)
        for (int i = 1; i <= irmao->n; i++)
            irmao->filhos[i-1] = irmao->filhos[i];

    filho->n++;
    irmao->n--;
}

void preencher(NoArvoreB* no, int idx) {
    if (idx != 0 && no->filhos[idx-1]->n >= no->t)
        emprestarDoAnterior(no, idx);
    else if (idx != no->n && no->filhos[idx+1]->n >= no->t)
        emprestarDoProximo(no, idx);
    else {
        if (idx != no->n)
            fundir(no, idx);
        else
            fundir(no, idx-1);
    }
}

void removerChave(NoArvoreB* no, int id) {
    int idx = 0;
    while (idx < no->n && id > no->cartas[idx].id)
        idx++;

    if (idx < no->n && no->cartas[idx].id == id) {
        if (no->folha) {
            for (int i = idx+1; i < no->n; i++)
                no->cartas[i-1] = no->cartas[i];
            no->n--;
        } else {
            if (no->filhos[idx]->n >= no->t) {
                Carta pred = obterPredecessor(no, idx);
                no->cartas[idx] = pred;
                removerChave(no->filhos[idx], pred.id);
            } else if (no->filhos[idx+1]->n >= no->t) {
                Carta succ = obterSucessor(no, idx);
                no->cartas[idx] = succ;
                removerChave(no->filhos[idx+1], succ.id);
            } else {
                fundir(no, idx);
                removerChave(no->filhos[idx], id);
            }
        }
    } else {
        if (no->folha) {
            printf("Carta com ID %d nao encontrada!\n", id);
            return;
        }

        bool ultimo = (idx == no->n);

        if (no->filhos[idx]->n < no->t)
            preencher(no, idx);

        if (ultimo && idx > no->n)
            removerChave(no->filhos[idx-1], id);
        else
            removerChave(no->filhos[idx], id);
    }
}

void remover(ArvoreB* arv, int id) {
    if (!arv->raiz) {
        printf("Arvore vazia!\n");
        return;
    }

    removerChave(arv->raiz, id);

    if (arv->raiz->n == 0) {
        NoArvoreB* tmp = arv->raiz;
        if (arv->raiz->folha)
            arv->raiz = NULL;
        else
            arv->raiz = arv->raiz->filhos[0];
        free(tmp->cartas);
        free(tmp->filhos);
        free(tmp);
    }
}

// main menu
int main() {
    int t;
    printf("Informe o grau minimo da Arvore B (t >= 2): ");
    scanf("%d", &t);

    ArvoreB* arv = criarArvore(t);

    int opcao;
    do {
        printf("\n--- MENU DE CARTAS MAGIC ---\n");
        printf("1 - Inserir carta\n");
        printf("2 - Buscar carta\n");
        printf("3 - Remover carta\n");
        printf("4 - Imprimir arvore\n");
        printf("5 - Imprimir em ordem\n");
        printf("0 - Sair\n");
        printf("Escolha: ");
        scanf("%d", &opcao);

        if (opcao == 1) {
            Carta carta;
            printf("Digite o ID da carta: ");
            scanf("%d", &carta.id);
            printf("Digite o nome da carta: ");
            scanf(" %[^\n]", carta.nome);
            printf("Digite a cor da carta: ");
            scanf(" %[^\n]", carta.cor);
            printf("Digite o custo de mana: ");
            scanf("%d", &carta.custo);
            printf("Digite o tipo da carta: ");
            scanf(" %[^\n]", carta.tipo);
            inserir(arv, carta);
        } 
        else if (opcao == 2) {
            int id;
            printf("Digite o ID da carta para buscar: ");
            scanf("%d", &id);
            int pos;
            NoArvoreB* res = buscar(arv->raiz, id, &pos);
            if (res)
                printf("Carta encontrada: [ID: %d | Nome: %s | Cor: %s | Custo: %d | Tipo: %s]\n",
                       res->cartas[pos].id, res->cartas[pos].nome, res->cartas[pos].cor,
                       res->cartas[pos].custo, res->cartas[pos].tipo);
            else
                printf("Carta nao encontrada!\n");
        } 
        else if (opcao == 3) {
            int id;
            printf("Digite o ID da carta para remover: ");
            scanf("%d", &id);
            remover(arv, id);
        }
        else if (opcao == 4) {
            printf("Estrutura da Arvore B:\n");
            imprimirArvore(arv->raiz, 0);
        }
        else if (opcao == 5) {
            printf("Cartas em ordem crescente de ID:\n");
            imprimirOrdenado(arv->raiz);
        }
        else if (opcao == 0) {
            printf("Encerrando programa...\n");
        }
        else {
            printf("Opcao invalida!\n");
        }
    } while (opcao != 0);

    return 0;
}

