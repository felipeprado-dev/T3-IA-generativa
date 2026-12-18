#include "../src/acessibilidade.h"
#include "../src/narracao.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define ARQ "acessibilidade_teste.txt"

static void escrever(const char *conteudo) {
    FILE *f = fopen(ARQ, "w");
    assert(f);
    fputs(conteudo, f);
    fclose(f);
}

int main(void) {
    Acessibilidade a = acessibilidade_padrao();
    assert(!a.narracao && !a.legendas && !a.alto_contraste && a.ritmo == RITMO_NORMAL);

    // Alternar e textos da tela de opções
    acessibilidade_alternar(&a, OPCAO_CONTRASTE);
    assert(a.alto_contraste && strcmp(acessibilidade_valor(&a, OPCAO_CONTRASTE), "Ligado") == 0);
    acessibilidade_alternar(&a, OPCAO_CONTRASTE);
    assert(!a.alto_contraste && strcmp(acessibilidade_valor(&a, OPCAO_CONTRASTE), "Desligado") == 0);
    for (int i = 0; i < TOTAL_RITMOS; i++) acessibilidade_alternar(&a, OPCAO_RITMO);
    assert(a.ritmo == RITMO_NORMAL);
    acessibilidade_alternar(&a, OPCAO_RITMO);
    assert(a.ritmo == RITMO_LENTO && strcmp(acessibilidade_valor(&a, OPCAO_RITMO), "Lento") == 0);
    assert(acessibilidade_fator_ritmo(&a) > 1.0f);
    for (int k = 0; k < TOTAL_OPCOES; k++) {
        assert(*acessibilidade_rotulo((OpcaoAcessibilidade)k));
        assert(*acessibilidade_descricao((OpcaoAcessibilidade)k));
    }

    // Texto maior só aumenta o que é pequeno
    assert(acessibilidade_tamanho_texto(&a, 14) == 14);
    a.texto_grande = true;
    assert(acessibilidade_tamanho_texto(&a, 14) == 18 && acessibilidade_tamanho_texto(&a, 30) == 30);

    // Salvar e carregar
    a = acessibilidade_padrao();
    a.narracao = a.daltonismo = a.reduzir_movimento = true;
    a.ritmo = RITMO_MUITO_LENTO;
    assert(acessibilidade_salvar(ARQ, a));
    Acessibilidade b;
    assert(acessibilidade_carregar(ARQ, &b));
    assert(memcmp(&a, &b, sizeof a) == 0);

    // Arquivo ausente, vazio ou inválido volta ao padrão
    remove(ARQ);
    assert(!acessibilidade_carregar(ARQ, &b) && !b.narracao);
    escrever("");
    assert(!acessibilidade_carregar(ARQ, &b) && !b.narracao);
    escrever("narracao 7\nritmo 9\n");
    assert(!acessibilidade_carregar(ARQ, &b) && !b.narracao && b.ritmo == RITMO_NORMAL);
    escrever("desconhecida 1\nlegendas 1\n");
    assert(acessibilidade_carregar(ARQ, &b) && b.legendas && !b.narracao);
    remove(ARQ);
    puts("Acessibilidade: padrao, alternar, salvar, carregar e arquivo invalido OK");

    // Limpeza do texto falado
    char s[64];
    assert(narracao_limpar("  Bia\nusou\t Espadada  ", s, sizeof s) == strlen("Bia usou Espadada"));
    assert(strcmp(s, "Bia usou Espadada") == 0);
    narracao_limpar("--help e mais", s, sizeof s);
    assert(strcmp(s, "help e mais") == 0);
    narracao_limpar("Prisão Glacial", s, sizeof s);
    assert(strcmp(s, "Prisão Glacial") == 0);
    narracao_limpar("ãããã", s, 6); // 5 bytes úteis: não corta o terceiro ã ao meio
    assert(strcmp(s, "ãã") == 0);
    narracao_limpar("aã", s, 4); // cabe exatamente: mantém o ã inteiro
    assert(strcmp(s, "aã") == 0);
    assert(narracao_limpar("", s, sizeof s) == 0 && !*s);
    assert(narracao_limpar(NULL, s, sizeof s) == 0);

    // Com a voz desligada, a mensagem fica guardada para as legendas
    narracao_definir_voz(false);
    unsigned v = narracao_versao();
    narracao_falar("Vez de Bia", true);
    assert(narracao_versao() == v + 1 && strcmp(narracao_ultima(), "Vez de Bia") == 0);
    narracao_falar("   ", false);
    assert(narracao_versao() == v + 1);
    narracao_atualizar();
    narracao_finalizar();
    puts("Narracao: limpeza do texto, UTF-8 e legendas sem voz OK");
    return 0;
}
