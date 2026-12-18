#ifndef NARRACAO_H
#define NARRACAO_H

#include <stdbool.h>
#include <stddef.h>

#define NARRACAO_TAM 512

/* Narração por voz usando o sintetizador do próprio sistema:
   Windows: System.Speech via PowerShell (processo único, texto pela entrada padrão).
   Linux: espeak-ng, espeak ou spd-say. macOS: say.
   Sem sintetizador, o jogo segue normalmente e a mensagem fica disponível para as legendas. */

void narracao_inicializar(void);
void narracao_finalizar(void);

/* Chamar uma vez por quadro: inicia a próxima fala da fila quando a anterior termina. */
void narracao_atualizar(void);

void narracao_definir_voz(bool ligada);
bool narracao_voz_ligada(void);
/* Indica se algum sintetizador foi encontrado. */
bool narracao_disponivel(void);

/* interromper = true descarta o que estava sendo dito (navegação em menus).
   interromper = false entra na fila (eventos do combate). */
void narracao_falar(const char *texto, bool interromper);

/* Última mensagem e um contador que muda a cada mensagem nova. */
const char *narracao_ultima(void);
unsigned narracao_versao(void);

/* Troca quebras e caracteres de controle por espaço, junta espaços, remove espaços e hífens do início.
   Mantém UTF-8. Retorna o tamanho do texto limpo. */
size_t narracao_limpar(const char *entrada, char *saida, size_t tamanho);

#endif
