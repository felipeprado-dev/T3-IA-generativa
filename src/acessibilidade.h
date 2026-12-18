#ifndef ACESSIBILIDADE_H
#define ACESSIBILIDADE_H

#include <stdbool.h>

#define ACESSIBILIDADE_ARQUIVO "acessibilidade.txt"

/* Opções de acessibilidade. Não depende da raylib, para poder ser testada. */
typedef enum {
    OPCAO_NARRACAO = 0,  // voz sintetizada do sistema lê menus e combate
    OPCAO_LEGENDAS,      // a mesma mensagem aparece escrita na tela
    OPCAO_CONTRASTE,     // painéis opacos, texto branco e bordas fortes
    OPCAO_TEXTO_GRANDE,  // aumenta os textos pequenos
    OPCAO_DALTONISMO,    // azul e laranja no lugar de verde e vermelho, mais a marca ALVO
    OPCAO_MOVIMENTO,     // reduz tremores, rastros e piscadas
    OPCAO_RITMO,         // tempo de espera antes do turno inimigo
    TOTAL_OPCOES
} OpcaoAcessibilidade;

#define RITMO_NORMAL 0
#define RITMO_LENTO 1
#define RITMO_MUITO_LENTO 2
#define TOTAL_RITMOS 3

typedef struct {
    bool narracao;
    bool legendas;
    bool alto_contraste;
    bool texto_grande;
    bool daltonismo;
    bool reduzir_movimento;
    int ritmo;
} Acessibilidade;

Acessibilidade acessibilidade_padrao(void);

/* Lê o arquivo. Ausente ou inválido: preenche o padrão e retorna 0. Linhas desconhecidas são ignoradas. */
int acessibilidade_carregar(const char *caminho, Acessibilidade *a);
int acessibilidade_salvar(const char *caminho, Acessibilidade a);

/* Liga/desliga a opção. O ritmo avança em ciclo. */
void acessibilidade_alternar(Acessibilidade *a, OpcaoAcessibilidade opcao);

/* Textos usados na tela de opções e na narração. */
const char *acessibilidade_rotulo(OpcaoAcessibilidade opcao);
const char *acessibilidade_valor(const Acessibilidade *a, OpcaoAcessibilidade opcao);
const char *acessibilidade_descricao(OpcaoAcessibilidade opcao);

/* Multiplica a espera antes de cada turno inimigo. */
float acessibilidade_fator_ritmo(const Acessibilidade *a);

/* Tamanho de fonte efetivo: com texto grande, nada fica abaixo do mínimo. */
int acessibilidade_tamanho_texto(const Acessibilidade *a, int tamanho);

#endif
