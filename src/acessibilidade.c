#include "acessibilidade.h"
#include <stdio.h>
#include <string.h>

static const char *chaves[TOTAL_OPCOES] = {
    "narracao", "legendas", "alto_contraste", "texto_grande", "daltonismo", "reduzir_movimento", "ritmo"
};

static const char *rotulos[TOTAL_OPCOES] = {
    "Narração por voz", "Legendas", "Alto contraste", "Texto maior",
    "Cores para daltonismo", "Reduzir movimento", "Ritmo do inimigo"
};

static const char *descricoes[TOTAL_OPCOES] = {
    "A voz do sistema lê menus, cartas, alvos e o resultado de cada jogada.",
    "Mostra na tela o texto da narração e dos sons do combate.",
    "Painéis opacos, texto branco e bordas amarelas mais fortes.",
    "Aumenta os textos pequenos das barras, cartas e dicas.",
    "Azul para aliados, laranja para inimigos e a marca ALVO no alvo.",
    "Remove tremores de tela, rastros e o cursor piscando.",
    "Aumenta a espera antes de cada ataque inimigo."
};

static const char *ritmos[TOTAL_RITMOS] = {"Normal", "Lento", "Muito lento"};

Acessibilidade acessibilidade_padrao(void) {
    return (Acessibilidade){false, false, false, false, false, false, RITMO_NORMAL};
}

static int *campo_int(Acessibilidade *a, OpcaoAcessibilidade opcao) {
    return opcao == OPCAO_RITMO ? &a->ritmo : NULL;
}

static bool *campo_bool(Acessibilidade *a, OpcaoAcessibilidade opcao) {
    switch (opcao) {
        case OPCAO_NARRACAO: return &a->narracao;
        case OPCAO_LEGENDAS: return &a->legendas;
        case OPCAO_CONTRASTE: return &a->alto_contraste;
        case OPCAO_TEXTO_GRANDE: return &a->texto_grande;
        case OPCAO_DALTONISMO: return &a->daltonismo;
        case OPCAO_MOVIMENTO: return &a->reduzir_movimento;
        default: return NULL;
    }
}

int acessibilidade_carregar(const char *caminho, Acessibilidade *a) {
    if (!a) return 0;
    *a = acessibilidade_padrao();
    if (!caminho) return 0;
    FILE *f = fopen(caminho, "r");
    if (!f) return 0;
    Acessibilidade lido = acessibilidade_padrao();
    char chave[32];
    int valor, reconhecidas = 0;
    while (fscanf(f, " %31s %d", chave, &valor) == 2) {
        for (int k = 0; k < TOTAL_OPCOES; k++) {
            if (strcmp(chave, chaves[k]) != 0) continue;
            int *n = campo_int(&lido, (OpcaoAcessibilidade)k);
            bool *b = campo_bool(&lido, (OpcaoAcessibilidade)k);
            if (n && valor >= 0 && valor < TOTAL_RITMOS) { *n = valor; reconhecidas++; }
            if (b && (valor == 0 || valor == 1)) { *b = valor; reconhecidas++; }
        }
    }
    fclose(f);
    if (!reconhecidas) return 0;
    *a = lido;
    return 1;
}

int acessibilidade_salvar(const char *caminho, Acessibilidade a) {
    if (!caminho) return 0;
    FILE *f = fopen(caminho, "w");
    if (!f) return 0;
    int ok = 1;
    for (int k = 0; k < TOTAL_OPCOES; k++) {
        int *n = campo_int(&a, (OpcaoAcessibilidade)k);
        bool *b = campo_bool(&a, (OpcaoAcessibilidade)k);
        ok &= fprintf(f, "%s %d\n", chaves[k], n ? *n : (b && *b)) > 0;
    }
    return fclose(f) == 0 && ok;
}

void acessibilidade_alternar(Acessibilidade *a, OpcaoAcessibilidade opcao) {
    if (!a) return;
    int *n = campo_int(a, opcao);
    bool *b = campo_bool(a, opcao);
    if (n) *n = (*n + 1) % TOTAL_RITMOS;
    if (b) *b = !*b;
}

const char *acessibilidade_rotulo(OpcaoAcessibilidade opcao) {
    return opcao >= 0 && opcao < TOTAL_OPCOES ? rotulos[opcao] : "";
}

const char *acessibilidade_descricao(OpcaoAcessibilidade opcao) {
    return opcao >= 0 && opcao < TOTAL_OPCOES ? descricoes[opcao] : "";
}

const char *acessibilidade_valor(const Acessibilidade *a, OpcaoAcessibilidade opcao) {
    if (!a || opcao < 0 || opcao >= TOTAL_OPCOES) return "";
    Acessibilidade copia = *a;
    int *n = campo_int(&copia, opcao);
    bool *b = campo_bool(&copia, opcao);
    if (n) return ritmos[*n >= 0 && *n < TOTAL_RITMOS ? *n : 0];
    return b && *b ? "Ligado" : "Desligado";
}

float acessibilidade_fator_ritmo(const Acessibilidade *a) {
    if (!a) return 1.0f;
    return a->ritmo == RITMO_MUITO_LENTO ? 5.0f : a->ritmo == RITMO_LENTO ? 2.5f : 1.0f;
}

int acessibilidade_tamanho_texto(const Acessibilidade *a, int tamanho) {
    const int minimo = 18;
    if (!a || !a->texto_grande) return tamanho;
    return tamanho < minimo ? minimo : tamanho;
}
