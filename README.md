# T3-IA-generativa
Trabalho T3 de Aplicações de IA Generativa — Desenvolvimento de Software

## Manjuba — seleção da equipe
Expansão do [projeto de Estruturas de Dados](https://github.com/otaviomartinez/projeto-manjuba) com apoio de IA no T3. O código original e as artes vieram da revisão 0842faa. A seleção, os baralhos por classe e o teste de equipe foram acrescentados nesta versão.

No Windows, com o GCC e o make do w64devkit no PATH e a raylib instalada em C:/raylib, execute na raiz do projeto:

    make
    make test
    ./jogo.exe

Para outro local de instalação, use make RAYLIB_PATH=C:/caminho/da/raylib. Mantenha assets ao lado do executável. No Linux o mesmo Makefile funciona com a raylib instalada no sistema (testado com a raylib 5.5).

O make test roda todas as suítes automáticas, incluindo estatísticas (tests/test_estatisticas.c), recorde (tests/test_recorde.c) e acessibilidade/narração (tests/test_acessibilidade.c).

O jogo começa no menu. Escolha **Jogar** para criar a equipe, **Como jogar** para consultar os controles, **Acessibilidade** para ajustar opções visuais, sonoras e de ritmo, ou **Sair** para fechar. Todas as telas podem ser operadas com mouse ou teclado.

![Menu inicial](docs/menu.png)

Clique nas setas para alternar classes. Clique no campo para digitar o nome ou use Tab / Shift+Tab. São aceitos até 12 caracteres por nome. Enter inicia a partida com os três nomes preenchidos. Esc volta ao menu.

## Controles

| Ação | Mouse | Teclado |
|---|---|---|
| Navegar menus, mapa, acampamento e pausa | mover / clicar | Setas, Tab (Shift+Tab volta), Enter ou Espaço |
| Escolher carta | clique na carta | 1, 2 ou 3 |
| Trocar alvo | passe o mouse sobre o alvo | Tab, setas (Shift+Tab volta) |
| Confirmar | clique no alvo ou na barra de vida | mesmo número, Enter ou Espaço |
| Cancelar | botão direito | Esc |
| Pausar | — | Esc (no mapa, acampamento ou combate) |
| Consultar combate (voz/legenda) | — | R (resumo), H (mão), I (inimigos) |
| Atalhos de acessibilidade | menu **Acessibilidade** | F1 (ajuda), F2 (voz), F3 (contraste), F4 (legendas) |

O teclado pula personagens derrotados e só funciona no turno do jogador, fora da pausa. O menu de pausa permite continuar, abrir **Acessibilidade**, voltar ao menu, sair e ajustar o volume.

A vida inicial é de 75 para o guerreiro, 60 para o arqueiro e 50 para o mago. A iniciativa depende da posição. Cada classe possui cinco cartas embaralhadas por herói. Os valores estão em avaliação. A direção visual B usa pixel art medieval baseada nos personagens originais. As artes foram geradas com IA e integradas pela raylib. O diretório assets/medieval contém o fundo, a folha de personagens e os 15 ícones de cartas. As imagens originais foram preservadas em assets. As molduras e barras de vida são desenhadas em src/interface.c.

## Combate com efeitos

Passe o mouse sobre uma carta para consultar sua descrição. Toda carta é confirmada no alvo: ataques individuais em um inimigo, Luz Arcana em um aliado, área em qualquer inimigo e autocura no próprio herói. O botão direito cancela a seleção.

Cada personagem tem contadores próprios. Gelo impede uma ação. O inimigo fica imune a novo congelamento por duas oportunidades de agir, ou três se for o chefe. Durante a imunidade, a carta ainda causa dano. Fogo e veneno agem antes do ataque. Sangramento age depois de um ataque realizado. Os efeitos expiram ao término da fase, mas a vida e os baralhos continuam.

A marca e o bônus pessoal do arqueiro valem para golpes individuais. Vulnerabilidade e eletrificação também respondem a golpes diretos de área. Dano periódico e propagação elétrica não ativam outros efeitos. Terremoto reduz o próximo ataque à metade. Fortaleza renova o escudo até oito pontos.

![Seleção de alvo](docs/alvos.png)
![Prisão Glacial](docs/gelo.png)

### Simulação de balanceamento

Execute make simular.exe, depois ./simular.exe e ./simular.exe tatico. Cada estratégia testa todas as 27 formações, com sementes de 0 a 99 e limite de 300 ações. A primeira usa o primeiro ataque no primeiro inimigo vivo. A segunda pontua golpes e alvos considerando eliminações, dano e controle. Nenhuma usa cura. G indica guerreiro, A arqueiro e M mago. Resultados desta compilação em docs/simulacoes.txt. As taxas medem apenas essas estratégias, não a dificuldade para jogadores humanos.

## Versão B anterior aos efeitos

![Tela de seleção](docs/Equipe-B.png)
![Primeiro combate](docs/Batalha-B.png)

[Combate com o chefe](docs/Chefe-B.png) · [Planejamento inicial](docs/PROJETO.md)

O planejamento descreve a proposta original. O menu está disponível. A campanha possui cinco batalhas, duas bifurcações e um acampamento. Escolha um destino dourado no mapa ou clique na prévia. No acampamento, cada sobrevivente recupera até 18 PV. Os testes antigos e o simulador original usam as três batalhas clássicas.

## Clareira e habilidades inimigas

A arena é renderizada em 320 × 180 e ampliada quatro vezes com filtro de ponto. Textos e controles usam a resolução da janela. Os novos arquivos clareira.png e inimigos.png foram gerados com IA a partir das artes do projeto.

O aviso acima da barra de vida indica a próxima ação. O gelo adia a ação anunciada. O Errante usa Soco. O Lanceiro alterna Finta e Estocada. O Xamã alterna Névoa em área e Orbe individual. O Ogro alterna Punho, Esmagar e Abalo em área.

Use make test_interface.exe e ./test_interface.exe para o teste gráfico em janela oculta. As capturas usam estados preparados de teste. As simulações não usam cura e ainda mostram vantagem dos guerreiros.

## Caminhos de herói

Na campanha, vença a Clareira e a Floresta ou as Ruínas para chegar ao único acampamento. Selecione um sobrevivente, compare suas duas especializações e confirme. Até confirmar é possível voltar. Só esse herói muda, incluindo duas cartas e seus efeitos. A equipe recupera até 18 PV por sobrevivente. A especialização vale até o fim da partida.

- Guerreiro • Berserker ou Templário
- Caçador (ARQUEIRO no código) • Assassino ou Sniper
- Mago • Ajudante ou Vampira

No Windows, depois de compilar, use Testar-Caminhos.cmd ou jogo.exe --acampamento para entrar com um trio de demonstração. A versão padrão abre no menu. Para executar a análise da campanha, use make simular_caminhos.exe e ./simular_caminhos.exe. Os dados em docs/balanco.txt usam uma estratégia fixa com cura. O simulador anterior é exclusivo das três fases clássicas.

![Mapa](docs/rotas.png)
![Acampamento](docs/pouso.png)
![Caminhos do guerreiro](docs/opcoes2.png)
![Caminhos do caçador](docs/opcoes1.png)
![Caminhos do mago](docs/opcoes0.png)

As novas artes de ambientes, personagens e habilidades foram produzidas com IA generativa e integradas em pixel art na raylib.

## Sons

O módulo src/audio.c toca efeitos ao jogar carta, causar ou receber dano, curar e vencer, além de uma música em loop. Os arquivos ficam em assets/sons (carta, dano, cura, vitoria e musica, em .wav, .ogg ou .mp3). Se algum faltar ou estiver corrompido, o jogo segue sem aquele som. Sem placa de som, roda mudo.

Os sons atuais são 8-bit, gerados por código em tools/gerar_sons.py com auxílio de IA. Não há áudio de terceiros. Detalhes em assets/sons/CREDITOS.txt. Para gerar de novo: python3 tools/gerar_sons.py.

## Resumo da campanha e recorde

Ao terminar a campanha, com vitória ou derrota, uma tela mostra fases vencidas, turnos jogados, dano causado, cura total e o herói que causou mais dano. A contagem fica em src/estatisticas.c, separada da interface, e zera a cada campanha nova. Turnos são as jogadas dos heróis. O dano total inclui veneno e fogo. O dano por herói conta só o causado na jogada dele. A cura do acampamento não entra.

O recorde fica em recorde.txt, ao lado do executável, e aparece no menu. Vale a campanha com mais fases vencidas e, no empate, a com menos turnos. Só é gravado se for melhor que o atual. Arquivo ausente ou inválido conta como sem recorde. Sair pela pausa não registra recorde.

## Acessibilidade

O menu **Acessibilidade** (no menu inicial e na pausa) reúne recursos para jogar sem mouse, com baixa visão, daltonismo, sensibilidade a movimento ou deficiência auditiva. As preferências ficam salvas em `acessibilidade.txt` ao lado do executável (src/acessibilidade.c e src/narracao.c).

- **Navegação completa por teclado**: menus, seleção de equipe (`Tab`/`Shift+Tab`, setas, `Enter`), mapa, acampamento, pausa, combate (`1`/`2`/`3`, `Tab`/setas, `Enter`/`Espaço`, `Esc`) e tela de resultado contam com anel de foco visível.
- **Narração por voz (`F2`)**: usa o sintetizador nativo do sistema sem dependências externas (`System.Speech` via PowerShell no Windows, `espeak-ng`/`espeak`/`spd-say` no Linux e `say` no macOS) para ler menus, cartas, alvos, intenções e resultados do combate. Em combate, `R` lê o resumo, `H` lê a mão e `I` lê os inimigos; `F1` lê a ajuda da tela atual.
- **Legendas na tela (`F4`)**: exibe na barra de legendas o texto da narração e dos eventos de combate.
- **Alto contraste (`F3`)**: painéis opacos pretos, bordas reforçadas, texto branco e destaque amarelo.
- **Texto maior**: amplia os textos pequenos das barras, cartas, intenções e dicas mantendo o ajuste automático dentro das caixas.
- **Cores para daltonismo**: troca verde/vermelho por azul (aliados/cura) e laranja (inimigos) e acrescenta a marca escrita **ALVO** acima do alvo selecionado.
- **Reduzir movimento**: remove tremores de tela, rastros, clarões, cursor piscando e animações de transição.
- **Ritmo do inimigo**: permite deixar a espera antes de cada ação inimiga em *Normal*, *Lento* ou *Muito lento*.

![Opções de acessibilidade](docs/acessibilidade.png)
![Combate acessível](docs/combate-acessivel.png)

## Modo Sereno e Desafio Clássico × Sereno

Na tela de seleção de equipe (botão **Modo Sereno** ou tecla `F5`), qualquer jogador pode optar pelo **Modo Sereno** — uma experiência confortável e sem pressa, com nome acolhedor e inclusivo:

- **Conforto automático**: ativa texto maior, legendas na tela, movimento reduzido e ritmo calmo do inimigo durante a partida, preservando as escolhas pessoais de voz, alto contraste e daltonismo sem sobrescrever o padrão do Modo Clássico.
- **Equilíbrio mais acolhedor**: heróis começam com +25% de vida (95 / 75 / 65 PV) e o descanso no acampamento recupera até 27 PV por sobrevivente.
- **Competição justa entre modos (`placar.txt`, `src/placar.c` e `tests/test_placar.c`)**: o menu **Placar Clássico × Sereno** e a tela final comparam os dois modos na mesma pontuação, usando critérios adaptados ao ritmo de cada estilo para que jogar com calma compita de igual para igual com jogar rápido:
  - **Modo Clássico** (*rapidez e precisão*): fases vencidas (`200/fase` + `150` por campanha completa), bônus de velocidade por turno (até `300`) e sobreviventes (`50/herói`).
  - **Modo Sereno** (*progresso e cuidado, sem pressa*): fases vencidas (`220/fase` + `160` por campanha completa), sobreviventes (`90/herói`) e cuidado por cura em combate (até `120`), **sem nenhuma penalidade por jogar em mais turnos**.

![Seleção de equipe no Modo Sereno](docs/equipe-sereno.png)
![Desafio Clássico × Sereno](docs/placar-duelo.png)
![Resumo final no Modo Sereno](docs/final-sereno.png)


