# Manjuba · Menu, criação do trio e cartas por classe

Plano técnico para o T3 de IA Generativa para Desenvolvimento de Software

**Situação** — A equipe já desenvolveu a base em C e raylib para Estruturas de Dados. Este documento propõe a expansão. As novas funcionalidades ainda precisam ser implementadas e testadas. O enunciado do T3 não esclarece a reutilização de trabalhos anteriores. Convém confirmar essa possibilidade com o docente e identificar a versão original na entrega.

## 1. O que muda para quem joga

Hoje a partida começa com Ana, Bruno e Carla. A proposta é permitir que o jogador experimente estratégias diferentes desde a montagem da equipe. Ele escolhe três heróis, dá um nome a cada um e pode repetir classes livremente. Cada herói mantém sua própria sequência de cartas durante a campanha.

### Menu principal

- **Nova partida** abre a criação do trio.
- **Como jogar** explica a ordem dos turnos, a mão de três cartas, o alvo automático e o retorno da carta usada ao fim da fila. Voltar retorna ao menu.
- **Sair** encerra a janela e libera os recursos carregados.

### Criação da equipe

Esboço para a janela atual de 1280 × 720. Os nomes e a composição ilustram uma escolha possível.

~~~text
                       MONTE SUA EQUIPE

     HERÓI 1              HERÓI 2              HERÓI 3
     [ retrato ]          [ retrato ]          [ retrato ]
     <  Mago  >           <  Mago  >           < Guerreiro >
     [ Luna   ]           [ Ravi   ]           [ Bia       ]

     Cartas de Luna · Mago
     Faísca    Meteoro    Nevasca    Pulso    Luz Arcana
     Selecione uma carta para consultar seu efeito.

     [ Voltar ]                              [ Iniciar partida ]
~~~

Cada coluna tem setas de classe e um campo de nome. Selecionar uma coluna atualiza a prévia inferior. Trocar a classe preserva o nome. A prévia mostra a composição do baralho, sem prometer a ordem de compra. Indicar a pendência ao lado do campo inválido. Durante o combate, destacar o herói ativo e identificar cada aliado pelo nome e pela posição.

## 2. Requisitos e verificações de aceitação

| ID | Comportamento | Como verificar |
|---|---|---|
| RF01 | Abrir no menu, sem executar combate | Abrir, aguardar, consultar as instruções e voltar. Nenhum turno deve avançar. Fechar diretamente no menu deve funcionar. |
| RF02 | Criar exatamente três heróis e permitir repetições | Iniciar com três magos e depois com dois magos e um guerreiro. Conferir nomes, retratos e classes na arena. |
| RF03 | Validar nomes antes de iniciar | Proposta de 1 a 12 caracteres após remover espaços externos. Recusar campo vazio, só espaços ou texto acima do limite. Testar João, apagar o ã e verificar o texto. |
| RF04 | Atualizar a prévia ao trocar a classe | Trocar somente o herói central. Conferir o nome preservado, as cinco cartas atualizadas e as demais colunas intactas. |
| RF05 | Montar baralhos exclusivos e independentes | Conferir os cinco IDs de cada fila. Usar a segunda carta do primeiro mago e comparar a fila completa dos outros dois antes e depois. |
| RF06 | Preservar rotação e efeitos | Com fila A B C D E, usar B. A fila deve virar A C D E B e a mão deve mostrar A C D. Conferir dano individual, área e limite de cura. |
| RF07 | Manter o trio entre fases | Registrar vida e filas após a ação vencedora. Avançar e conferir os mesmos valores, nomes e classes antes da primeira ação seguinte. |
| RF08 | Oferecer nova tentativa e retorno ao menu | Após derrota, repetir com o mesmo trio e vida cheia. Após vitória ou derrota, voltar ao menu e montar outro trio. Conferir ausência de cartas, temporizadores e mensagens da partida anterior. |

## 3. Baralhos propostos

Mago e guerreiro vieram da ideia da equipe. Arqueiro é uma sugestão de terceira classe. Os valores abaixo servem para o primeiro teste de equilíbrio. O número representa pontos de dano ou cura. Área atinge cada inimigo vivo. Cura beneficia apenas quem jogou a carta.

| Classe | Cinco cartas | Estratégia |
|---|---|---|
| Mago | Faísca (10), Meteoro (14), Nevasca (área 7), Pulso (área 5), Luz Arcana (cura 8) | Magias para enfrentar grupos |
| Guerreiro | Espadada (12), Investida (15), Terremoto (área 6), Curativo (cura 10), Bandagem (cura 6) | Resistência em combates sucessivos |
| Arqueiro | Flechada (12), Tiro Preciso (16), Disparo (11), Chuva de Setas (área 5), Repouso (cura 7) | Dano concentrado em um alvo |

Para comparar as classes, manter inicialmente os 60 pontos de vida e a iniciativa por posição de 12, 10 e 8. Testar trios puros e mistos contra grupos e contra o chefe. Registrar turnos, vida restante e derrotas com as mesmas sementes de teste. Ajustar os valores só depois de observar as partidas.

## 4. Como aproveitar o código atual

| Arquivo | Situação encontrada | Mudança planejada |
|---|---|---|
| `src/main.c` | Cria um Jogo local e passa seu endereço à interface | Inicializar com zeros para que sair antes da primeira partida seja seguro. Manter o mesmo endereço durante o jogo. |
| `src/interface.c` e `.h` | A abertura chama jogo_inicializar e a arena escolhe retratos por posição | Separar a abertura da janela da criação da partida. Usar TelaAtual para menu, instruções, criação e partida. Selecionar retrato por classe. |
| `src/personagem.c` e `.h` | Personagem já guarda nome e numero_baralho | Acrescentar ClasseHeroi e um valor sem classe para inimigos. Preservar o construtor atual e criar uma função específica para aliados que o reutilize. |
| `src/carta.c` e `.h` | Carta já representa ataque, cura, área e intensidade | Manter os efeitos. Definir IDs com nomes e ampliar o campo de nome da carta. |
| `src/classes.c` e `.h` (novos) | A lista de cartas está dentro de jogo_inicializar | Centralizar dados de cada classe e seus cinco IDs. Usar a mesma tabela na prévia e na criação do baralho. |
| `src/jogo.c` e `.h` | Cria três personagens fixos e insere todos os IDs em cada fila | Receber ConfigEquipe validada. Criar cada aliado com seu índice de baralho e inserir apenas os IDs da classe escolhida. |
| `src/baralho.c` | A fila circular já implementa uso, consulta e rotação | Preservar essas funções. Embaralhar uma cópia dos cinco IDs antes da inserção inicial. |
| `Makefile` e `tests/` | Há alvos para quatro testes | Adicionar o módulo de classes, suas dependências e testes de equipe, catálogo e integração do jogo sem abrir a janela. |

### Por que dois magos podem jogar de forma independente

O catálogo descreve o efeito de cada carta. A fila guarda a ordem em que um herói poderá usá-las. Dois magos podem consultar a mesma definição de Meteoro, mas cada um tem uma fila própria. O índice da fila continua sendo a posição do herói no trio. A classe determina quais IDs entram nessa fila.

Hoje o laço em jogo_inicializar usa NUM_CARTAS para inserir o catálogo inteiro. A proposta tem 15 definições, cinco por classe. A fila comporta dez e a mão mostra três. Aumentar apenas NUM_CARTAS faria o programa tentar inserir 15 cartas em cada fila e ignorar falhas a partir da 11ª. Separar o tamanho do catálogo do tamanho do baralho e verificar o retorno de inserirCarta evita esse erro.

### Cuidados de integração

- **Partida e telas.** Manter EstadoJogo para os resultados da batalha. Só consultar o turno e atualizar o temporizador de inimigos na tela de partida. Processar um clique em uma única tela por quadro.
- **Nomes.** Os construtores atuais usam strcpy. Carta tem 15 bytes para nome e Personagem tem 50. Validar a capacidade incluindo o terminador, usar cópia limitada e tratar entrada e remoção por caractere UTF-8. Conferir a largura na tela e a fonte para acentos.
- **Retratos e cartas.** Hoje a interface carrega três retratos por posição e cinco texturas de carta. Associar retratos à classe e prever cartas desenhadas com texto e cor quando faltar uma ilustração. Liberar somente texturas carregadas.
- **Embaralhamento.** Inicializar a aleatoriedade uma vez por execução. Embaralhar cada fila apenas na criação da partida. Permitir semente fixa nos testes. Duas ordens iguais por acaso são válidas.
- **Memória.** Validar as três escolhas antes de alocar. Em caso de erro, liberar as filas já criadas e permanecer na criação com mensagem. Turno guarda ponteiros para personagens, por isso construir a partida no endereço definitivo. Para repetir, guardar apenas a configuração do trio e recriar o estado de jogo.

## 5. Ordem de implementação e registro do T3

1. **Classes e catálogo.** Preparar as definições de cartas e validar IDs, tamanhos e efeitos. Explicar a diferença entre catálogo, fila e mão usando o exemplo dos dois magos.
2. **Trio configurável.** Substituir a equipe fixa por uma configuração de teste. Executar RF05 a RF07 antes de integrar a tela. Preservar o funcionamento das três fases.
3. **Menu e criação.** Integrar as telas com a raylib, conectar a prévia à tabela de classes e passar as escolhas ao jogo. Executar RF01 a RF04.
4. **Reinício e apresentação.** Executar RF08, repetir os testes anteriores e registrar uma demonstração com classes repetidas. Ajustar legibilidade e equilíbrio. Deixar novas fases, novos comportamentos de inimigos e animações para uma etapa posterior.

**Verificação da base** — Na cópia local do ZIP, o jogo compilou com GCC e raylib no Windows. O comando `make test` terminou com sucesso para personagem, turno, batalha e baralho. A interface gráfica não foi testada nesta análise. Os critérios RF01 a RF08 são testes planejados.

**Registro por etapa** — Guardar o prompt real, os arquivos fornecidos, a proposta da IA, a decisão da equipe, a explicação das funções alteradas, o requisito relacionado, o teste executado, o resultado observado e a evidência. Separar as contribuições anteriores daquelas feitas no T3. Relatar correções apenas quando ocorrerem.
