# T3-IA-generativa
Trabalho T3 de Aplicações de IA Generativa — Desenvolvimento de Software

## Manjuba — seleção da equipe
Expansão do [projeto de Estruturas de Dados](https://github.com/otaviomartinez/projeto-manjuba) com apoio de IA no T3. O código original e as artes vieram da revisão 0842faa. A seleção, os baralhos por classe e o teste de equipe foram acrescentados nesta versão.

No Windows, com o GCC e o make do w64devkit no PATH e a raylib instalada em C:/raylib, execute na raiz do projeto:

    make
    make test
    ./jogo.exe

Para outro local de instalação, use make RAYLIB_PATH=C:/caminho/da/raylib. Mantenha assets ao lado do executável.

O jogo começa no menu. Clique em **Jogar** para criar a equipe, **Como jogar** para consultar os controles ou **Sair** para fechar. Voltar retorna ao menu.

![Menu inicial](docs/menu.png)

Clique nas setas para alternar classes. Clique no campo para digitar o nome ou use Tab. São aceitos até 12 caracteres por nome. Enter inicia a partida com os três nomes preenchidos. Clique nas cartas para jogar. Esc fecha a janela.

A vida inicial é de 75 para o guerreiro, 60 para o arqueiro e 50 para o mago. A iniciativa depende da posição. Cada classe possui cinco cartas embaralhadas por herói. Os valores estão em avaliação. A direção visual B usa pixel art medieval baseada nos personagens originais. As artes foram geradas com IA e integradas pela raylib. O diretório assets/medieval contém o fundo, a folha de personagens e os 15 ícones de cartas. As imagens originais foram preservadas em assets. As molduras e barras de vida são desenhadas em src/interface.c.

## Combate com efeitos

Passe o mouse sobre uma carta para consultar sua descrição. Ataques individuais e Luz Arcana exigem um segundo clique no alvo ou na barra de vida. O botão direito cancela a seleção. Área e autocura têm efeito imediato.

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
