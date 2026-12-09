# Birds&Cashews

Jogo em C++17 em que você é um pássaro, controlado pelo próprio corpo diante da webcam. Você voa em primeira pessoa por uma
ilha de cajueiros gigantes, coleta cajus e leva ao seu ninho para melhorar o pássaro ou o ninho. Até 6 jogadores dividem o
mesmo mundo pela rede local e conversam por voz de proximidade.

A pose do jogador vem do modelo YOLOv8n-pose, executado pelo módulo DNN do OpenCV na CPU. O mundo é desenhado com OpenGL,
e a janela, o som e o microfone usam SDL2.

## Instalar (sem compilar)

Na página de [Releases](https://github.com/fermneto/Birds-Cashews/releases) há um instalador para cada sistema:

| Sistema | Arquivo | Como abrir |
|---|---|---|
| Windows 10/11 (64 bits) | `Birds-Cashews-…-Windows-Instalador.exe` | Execute e siga o assistente. Não pede administrador. Se o SmartScreen avisar, clique em *Mais informações* > *Executar assim mesmo* |
| Linux (x86_64) | `Birds-Cashews-…-Linux-x86_64.AppImage` | Dê permissão de execução e abra com dois cliques |
| macOS (Apple Silicon) | `Birds-Cashews-…-macOS-AppleSilicon.dmg` | Arraste para Aplicativos. Na primeira vez: botão direito no app > *Abrir* |

Todas as versões jogam juntas na mesma rede local. Os instaladores são gerados pelo GitHub Actions
(`.github/workflows/release.yml`) a cada tag `v*`, por exemplo `git tag v1.0.0 && git push origin v1.0.0`.

## Começo rápido

Em um Linux Ubuntu ou Debian:

```bash
# 1. Instalar as dependências
sudo apt install git g++ make pkg-config libopencv-dev libsdl2-dev libgl-dev libopus-dev libglm-dev

# 2. Baixar o código
git clone https://github.com/fermneto/Birds-Cashews.git
cd Birds-Cashews

# 3. Compilar
make -j8

# 4. Jogar
./birds            # com o corpo, pela webcam
./birds --teclado  # sem webcam, pelo teclado
```

No menu, escolha **Jogar sozinho**, **Hospedar sala** ou **Entrar em sala**. Os detalhes de cada passo estão nas seções
abaixo.

## Situação

O jogo está completo e validado. Voo pelo corpo, cajus, ninho, upgrades, menus, record, NPCs, multiplayer, voz, roubo
de ninhos, colisão em mergulho e cajus caindo no mundo estão na `main` e foram testados com janela, webcam, som e dois
computadores em rede. O diagrama UML de classes está em [`docs/DIAGRAMA_CLASSES.md`](docs/DIAGRAMA_CLASSES.md). A situação de cada tarefa está em
[`docs/DIVISAO_TRABALHO.md`](docs/DIVISAO_TRABALHO.md).

## Dependências

Linux com webcam, testado no Ubuntu 22.04 ou mais recente. O jogo também roda sem webcam, pelo teclado.

| Pacote (Ubuntu/Debian) | Para quê |
|---|---|
| `g++`, `make`, `pkg-config` | Compilação |
| `libopencv-dev` | Webcam e detecção de pose (módulo DNN) |
| `libsdl2-dev` | Janela, teclado, som e microfone |
| `libgl-dev` | OpenGL |
| `libopus-dev` | Compressão da voz |
| `libglm-dev` | Matemática 3D |

```bash
sudo apt install g++ make pkg-config libopencv-dev libsdl2-dev libgl-dev libopus-dev libglm-dev
```

## Compilar

```bash
make -j8
```

O executável `birds` fica na raiz do repositório. `make clean` apaga a compilação.

### No Windows

Pelo [MSYS2](https://www.msys2.org), no terminal *UCRT64*:

```bash
pacman -S make mingw-w64-ucrt-x86_64-{gcc,pkgconf,opencv,SDL2,opus,glm}
make -j8
./birds.exe --selftest
```

### No macOS

```bash
brew install pkg-config opencv sdl2 opus glm
make -j8
```

## Rodar

```bash
./birds            # voa com o corpo, pela webcam
./birds --teclado  # voa com o teclado, sem webcam
```

O jogo procura `models/` e `assets/` ao lado do executável. Os perfis, o record e o mundo (`mundo.txt`, com os cajus
já colhidos) ficam em `saves/`, também ao lado do executável. Só quem joga sozinho ou hospeda salva o mundo. Se a webcam não abrir, a calibração oferece continuar pelo teclado.

| Opção | O que faz |
|---|---|
| `--teclado` | Joga com o teclado |
| `--camera N` | Usa a webcam de índice `N` |
| `--gestos [camera]` | Abre o laboratório de gestos, que mostra a pose e o gesto reconhecido |
| `--selftest` | Roda os testes automáticos |
| `--benchmark` | Mede o tempo de inferência da pose |
| `--camera-test [segundos] [camera]` | Mede a detecção de pose com a webcam |
| `--render-test PASTA` | Grava imagens de pontos de vista conhecidos em `PASTA`, sem janela visível |
| `--soak [segundos]` | Roda o jogo sem janela visível por um tempo, para testar estabilidade |
| `--rede-teste host [segundos]` | Hospeda uma sala sem janela |
| `--rede-teste entrar IP [semente]` | Entra em uma sala sem janela, coleta e entrega 2 cajus |
| `--voz-teste` | Toca a sua voz como um pássaro virtual que circula ao redor. Use fones. Ctrl+C sai |
| `--voz-teste arquivo SAIDA.wav` | Gera um WAV de demonstração da voz, sem microfone |
| `--help` | Lista as opções |

O `--selftest` grava em pastas temporárias e não altera `saves/`. O `--render-test` cria em `saves/` perfis de exemplo,
como "Jogador" e "Ninho maximo".

## Como jogar

### Ciclo

1. Voe até um cajueiro. Os cajus nascem nas copas e reaparecem com o tempo.
2. Passe perto de um caju para coletar. A carga começa com 3 cajus.
3. Pouse no seu ninho, indicado pela bússola do HUD. O menu do ninho abre sozinho.
4. Cada caju entregue soma 1 ao seu total e vira moeda.
5. Gaste a moeda com **comer** (velocidade, agilidade, carga e alcance da coleta) ou **investir** (defesa, alarme, cofre e
   tamanho do ninho). Depois, bata os braços para decolar.

O record é o maior total de cajus entregues entre os perfis daquele computador. Um aviso aparece quando você o ultrapassa.
As regras completas estão em [`docs/PLANO.md`](docs/PLANO.md).

### Roubo e colisões

- Pouse no ninho de um rival para roubar. Uma barra enche e, a cada volta, um caju vai para a sua carga. Bata os braços
  para fugir. Cajus roubados viram moeda, mas não somam no seu total nem no record.
- Defesa deixa o roubo mais lento, o Cofre guarda parte das moedas e o Alarme mostra na bússola quem está roubando.
- Mergulhe em quem carrega cajus para derrubar toda a carga. Bater com força numa árvore derruba um caju.
- Cajus derrubados caem até o chão e ficam 30 s para quem chegar primeiro.
- Quem sobe até o teto (cerca de 410 m) chama um avião. Ele aparece ao longe, com o ronco do motor crescendo, e vem
  direto em você. Não há aviso na tela: desça antes que ele chegue. Se acertar, você despenca mais de 200 m, fica tonto
  por um instante e perde a carga.

### Limite do mapa

A ilha é cercada de mar. Perto do limite aparecem a sombra de uma baleia gigante debaixo da água, bolhas, espirros e um
ronco grave: é hora de voltar. Não há aviso na tela. Quem passa do limite é abocanhado pela baleia, que salta em arco
até a altura do pássaro, até mesmo no teto de voo (quanto mais alto, mais longo o salto), cai de volta no mar com ele,
mastiga um pouco e cospe o pássaro com força para o meio da ilha. Durante o ataque a câmera sai para a terceira pessoa, para você ver a
baleia e o arremesso, e volta para a primeira pessoa quando o voo é devolvido. Os cajus da carga caem no mar e se perdem.
Todos na sala veem a baleia.

### Com o corpo

Fique de frente para a webcam, perto o bastante para aparecer da cintura para cima, com os ombros e as duas mãos no
quadro. As pernas não são usadas. A tela de calibração confere os ombros e as mãos antes de jogar e pede uma mão em cada
borda do vídeo (esquerda, direita, alto e baixo), em qualquer ordem e com as duas mãos ao mesmo tempo: abra os braços e
depois leve uma mão ao alto e baixe a outra até a cintura. Com tudo marcado, ela segue sozinha. A imagem
é espelhada, como um espelho.

| Gesto | Efeito |
|---|---|
| Descer os dois punhos rapidamente | Bate as asas e empurra o pássaro. Também decola do ninho |
| Braços abertos na altura dos ombros | Plana, perdendo altura devagar |
| Braços erguidos acima dos ombros | Sobe, trocando velocidade por altitude |
| Braços abaixados junto ao corpo | Mergulha e acelera |
| Inclinar a linha entre os punhos | Faz a curva, como um avião |
| Erguer o braço esquerdo por 0,7 s | Nos menus, passa para a próxima opção. Mantido erguido, segue passando a cada 0,4 s após meio segundo |
| Erguer o braço direito por 0,7 s | Nos menus, confirma. Para confirmar de novo, abaixe e erga outra vez |

No menu do ninho, a primeira escolha é entre comer (braço esquerdo) e investir (braço direito). Dentro de uma lista, o
braço esquerdo passa para a próxima opção e o direito compra. Aqui o braço mantido não repete: cada opção pede um gesto.

### Com o teclado

| Tecla | Efeito |
|---|---|
| Espaço | Bate as asas e decola do ninho |
| A e D, ou setas esquerda e direita | Curva |
| S ou seta para baixo | Mergulha |
| Q e E | Equivalem a erguer o braço esquerdo e o direito |
| Setas, Enter e Esc | Navegam, confirmam e voltam nos menus |
| Esc | Pausa durante o voo |
| F11 | Alterna a tela cheia |

Sem nenhuma tecla, o pássaro plana.

## Multiplayer na rede local

Um jogador hospeda e os outros entram, até 6 no total. Todos precisam estar na mesma rede e com a mesma versão do jogo.

1. No primeiro computador, escolha **Hospedar sala** no menu principal.
2. Nos outros, escolha **Entrar em sala**. A sala aparece na lista. Se não aparecer, digite o IP do host, que pode ser
   visto com `hostname -I`.

O jogo usa UDP na porta 42917. Se a sala não for encontrada, verifique se a rede permite comunicação entre os
dispositivos e se o firewall libera essa porta. Redes de celular em modo hotspot às vezes bloqueiam a descoberta
automática, e nesse caso o IP digitado resolve.

Na sala, o nome de cada jogador aparece acima do pássaro dele quando ele está a menos de 130 m, sumindo aos poucos a
partir de 90 m. As copas e o relevo escondem o nome de quem está atrás deles.

A voz por proximidade funciona só dentro de uma sala. Ela é transmitida quando o jogador fala, com filtro de voz de
pássaro, volume pela distância e posição estéreo. Use fones para evitar eco.

Para testar na mesma máquina, abra `./birds` e hospede. Em outro terminal, abra `./birds --teclado` e entre pelo IP
`127.0.0.1`. O roteiro completo de teste está em [`docs/TESTE_REDE.md`](docs/TESTE_REDE.md).

## Testes automáticos

```bash
./birds --selftest   # ou make test
```

Os testes cobrem gestos, voo, cajus, ninho, perfis e record, interface, NPCs, pássaros procedurais, rede e voz. Eles não
abrem janela nem usam a webcam. Em 23/11/2026, a `main` passava em todas as 911 verificações. O programa termina com
código 0 quando tudo passa.

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `src/vision/` | Webcam, detecção de pose e reconhecimento de gestos |
| `src/input/` | Entrada pelo corpo e pelo teclado |
| `src/core/` | Laço principal do jogo e modos de teste |
| `src/world/` | Ilha gerada por semente e cajueiros |
| `src/entity/` | Pássaro do jogador e física de voo |
| `src/game/` | Cajus, ninho, upgrades e regras da partida |
| `src/save/` | Perfis, mundo salvo e record |
| `src/ui/` | Menus, calibração, HUD e sons |
| `src/procedural/` | Geração dos pássaros por semente |
| `src/ai/` | Ecossistema de NPCs |
| `src/net/` | Rede local, protocolo e replicação |
| `src/voice/` | Voz por proximidade |
| `src/gfx/` | Janela, OpenGL e desenho do mundo |
| `src/shared/` | Contratos entre os módulos |
| `assets/` | Imagens PNG, fonte e créditos |
| `models/` | Modelo de pose em ONNX |
| `tests/` | Programa de teste da rede em dois computadores |
| `tools/` | Script que gera as imagens de `assets/` |
| `docs/` | Plano, divisão do trabalho, testes de rede, créditos e uso de IA |

## Documentação

| Documento | Conteúdo |
|---|---|
| [`docs/PLANO.md`](docs/PLANO.md) | Regras do jogo, mecânicas, arquitetura e requisitos do enunciado |
| [`docs/DIVISAO_TRABALHO.md`](docs/DIVISAO_TRABALHO.md) | Tarefas, responsáveis e situação de cada uma |
| [`docs/TESTE_REDE.md`](docs/TESTE_REDE.md) | Roteiro para testar a rede em um ou dois computadores |
| [`docs/RESULTADOS_TESTE_REDE.md`](docs/RESULTADOS_TESTE_REDE.md) | Resultados dos testes de rede já feitos |
| [`docs/CREDITOS.md`](docs/CREDITOS.md) | Créditos e licenças de terceiros |
| [`docs/USO_DE_IA.md`](docs/USO_DE_IA.md) | Onde a IA foi usada no desenvolvimento e no jogo |
| [`docs/DIAGRAMA_CLASSES.md`](docs/DIAGRAMA_CLASSES.md) | Diagrama UML de classes, geral e por módulo |

## Créditos e licenças

- **Fonte:** Poppins Bold, da The Poppins Project Authors, sob a SIL Open Font License 1.1.
- **Modelo de pose:** YOLOv8n-pose, da Ultralytics, sob a licença AGPL-3.0.
- **Imagens e sons:** originais do projeto. As imagens são geradas por `tools/gerar_assets.py`, e os sons são sintetizados
  pelo código.

Os detalhes estão em [`docs/CREDITOS.md`](docs/CREDITOS.md). Este repositório ainda não define uma licença para o código
do jogo.

## Autores

Neto ([@fermneto](https://github.com/fermneto)) e Daniel ([@dnieldantas](https://github.com/dnieldantas)). Daniel pausou
a participação no projeto, e as tarefas dele passaram para o Neto.
