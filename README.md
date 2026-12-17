# T3-IA-generativa
Trabalho T3 de Aplicações de IA Generativa — Desenvolvimento de Software

## Manjuba — seleção da equipe
Expansão do [projeto de Estruturas de Dados](https://github.com/otaviomartinez/projeto-manjuba) com apoio de IA no T3. O código original e as artes vieram da revisão 0842faa. A seleção, os baralhos por classe e o teste de equipe foram acrescentados nesta versão.

No Windows, com o GCC e o make do w64devkit no PATH e a raylib instalada em C:/raylib, execute na raiz do projeto:

    make
    make test
    ./jogo.exe

Para outro local de instalação, use make RAYLIB_PATH=C:/caminho/da/raylib. Mantenha assets ao lado do executável.

Clique nas setas para alternar classes. Clique no campo para digitar o nome ou use Tab. São aceitos até 12 caracteres por nome. Enter inicia a partida com os três nomes preenchidos. Clique nas cartas para jogar. Esc fecha a janela.

A vida inicial é 60 e a iniciativa depende da posição. Cada classe possui cinco cartas embaralhadas por herói. Os valores estão em avaliação. A direção visual B usa pixel art medieval baseada nos personagens originais. As artes foram geradas com IA e integradas pela raylib. O diretório assets/medieval contém o fundo, a folha de personagens e os 15 ícones de cartas. As imagens originais foram preservadas em assets. As molduras e barras de vida são desenhadas em src/interface.c.

## Versão B

![Tela de seleção](docs/Equipe-B.png)
![Primeiro combate](docs/Batalha-B.png)

[Combate com o chefe](docs/Chefe-B.png) · [Planejamento inicial](docs/PROJETO.md)

O planejamento descreve a proposta original. Nesta versão, o jogo abre diretamente na seleção do trio. A prévia do baralho na seleção e o menu de instruções ainda não foram implementados.
