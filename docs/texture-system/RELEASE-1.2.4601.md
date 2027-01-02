Port de PC de Shadow of the Colossus com suporte a pacotes de texturas do PCSX2. É um **fork não oficial** do
[ShadowOfTheColossusPC](https://github.com/GenissonEmilio/ShadowOfTheColossusPC) de GenissonEmilio, feito sobre a
versão 1.2.46. Só Windows x86_64.

**Nenhum arquivo do jogo, imagem de disco ou pacote de texturas vem junto.** Você precisa do seu próprio disco
(USA SCUS-97472) e, para as texturas, de um pacote do PCSX2 obtido com o autor.

## O que muda em relação à 1.2.46

- Pacotes de texturas do PCSX2 funcionam direto pelo nome dos arquivos: sem dump, sem `texture-map.json` e sem PCSX2.
  Carregamento em segundo plano, limite de memória e cache em disco.
- Página **Texturas** no menu F1 e instalação do pacote por ZIP no launcher.
- Predefinições Low, Original, Medium, High e Ultra, que incluem o tamanho das texturas.
- Correções no Windows: abertura e menu F1 que caíam para 10 FPS ou menos com vídeo Intel e VSync, fechamento quando
  o som mudava de saída (TV por HDMI), e controle de PlayStation por Bluetooth sem botões no jogo.
- As atualizações do launcher vêm deste fork. Para voltar ao port original, baixe do repositório dele.

## Como instalar

1. Extraia o ZIP inteiro numa pasta nova e abra `ShadowOfTheColossusPC.exe`.
2. Escolha a imagem do seu disco. A preparação compila o jogo no seu PC (cerca de 15 minutos no PC de teste).
3. Em **Textures** (**Texturas**), use **Install ZIP…** para instalar o pacote.
4. Em **F1 > Graphics quality**, escolha a predefinição. Comece pela Medium.

Se você já usa o port original, seu perfil é copiado para a pasta `data` na primeira abertura; o original não é alterado.

## Desempenho medido

Intel Core i5-1135G7, Intel Iris Xe, 16 GB de RAM, OpenGL, pacote Sad Origami completo.

| Predefinição | Resolução, texturas | FPS médio | 1% mais lento |
| --- | --- | --- | --- |
| Low | 0,5x, 512 | 59,8 | 42,9 |
| Original | 1x, 1K | 59,6 | 36,4 |
| Medium | 1,5x, 1K | 59,9 | 52,4 |
| High | 2,5x, 2K | 57,3 | 26,1 |
| Ultra | 4x, 4K | 36,1 | 14,6 |

O jogo é limitado a 60 FPS. Os números são de uma execução por predefinição, num trajeto do santuário sem colosso, com
janela oculta e VSync desligado. Não são uma garantia para o jogo inteiro.

## O que não foi testado

- Edição PAL (sem disco), Linux, Android e macOS.
- A campanha inteira jogada por uma pessoa.
- Vulkan nesta versão final e outras placas de vídeo.

## Problemas conhecidos

- O pacote de referência não tem tudo: nos testes, 1.038 dos 1.183 arquivos dele foram usados pelo nome exato, e 127
  nunca apareceram.
- Algumas dicas do tutorial ficam em branco ou com outro texto, porque o autor do pacote mudou essas imagens.
- Os ícones de botões continuam os do port.
- A textura original pode aparecer por um instante antes da do pacote.

Lista completa em
[KNOWN_ISSUES.md](https://github.com/mr-henr/ShadowOfTheColossusPC/blob/v1.2.4601/docs/texture-system/KNOWN_ISSUES.md).

## Código e créditos

GPL-3.0 (launcher MIT). O código desta versão é a tag `v1.2.4601`; o pacote também traz o código usado na preparação em
`compiler/source`, e os avisos de terceiros em `compiler/licenses`. Os fontes das ferramentas do MSYS2 incluídas no
pacote estão listados no anexo `third-party-sources.txt`.

Port original: GenissonEmilio. Construído sobre Celosia (HenryKun55) e PS2Recomp (ran-j). Tradução para português:
Gledson999 e Mumm-Ra (STR Brasil). Shadow of the Colossus pertence à Sony e ao Team Ico. Projeto sem ligação com eles.

---

**English:** unofficial fork of GenissonEmilio's PC port (on 1.2.46) that loads PCSX2 texture packs by their file names.
Windows x86_64 only. No game data, disc image or texture pack is included. Launcher updates come from this fork. PAL,
Linux, Android and macOS were not tested.
