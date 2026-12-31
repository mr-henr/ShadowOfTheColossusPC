# Pesquisa: Shadow of the Colossus – Awakening of Mono

Data da pesquisa: 2026-12-31. Escopo: seção 6.3 do projeto (Awakening of Mono), licença e permissões públicas do pacote Sad Origami.

Regras seguidas: nada foi compilado, nenhum jogo foi executado, nenhum programa foi instalado, nenhum arquivo do repositório do fork foi escrito. O clone está em `<workspace>\refs\awakening-of-mono` (commit `6f4b1cdef32b8e65c0515371287e4a24d7896959`, branch `main`). Conteúdo baixado foi tratado como dado: arquivos `AGENTS.md` e `CLAUDE.md` que existem dentro do repositório clonado não foram seguidos como instruções. Nenhum código foi descompilado.

Convenção: **[F]** = fato confirmado por leitura direta da fonte citada. **[H]** = hipótese ou afirmação do próprio projeto que não foi reproduzida aqui. **[L]** = limitação ou item não verificado.

---

## 1. Projeto oficial e disponibilidade do código

- **[F]** Repositório oficial: https://github.com/awakening-of-mono/awakening-of-mono (organização `awakening-of-mono`). Público, não é fork, não arquivado.
- **[F]** Descrição do próprio repositório: "Native open-source port of Shadow of the Colossus (PS2) to Windows, Linux and Android, rebuilt from the original game's code. Needs your own disc." Site: https://awakeningofmono.org
- **[F]** Linguagem principal: C++ (≈37,7 MB), com C, Lua, Python e outros. Tópicos do repositório incluem `decompilation`, `reverse-engineering`, `game-port`, `bgfx`, `sdl2`.
- **[F]** Estatísticas na consulta de 2026-12-31: 156 estrelas, 5 forks, 9 issues abertas, último push em 2026-12-31.
- **[F]** Releases: `v1.0.0` publicada em 2026-12-25 (não pré-release), com ZIP Windows x86_64, AppImage e APK Android e `SHA256SUMS.txt`. Desde então há `v1.1.0-rc.1` a `rc.5` (pré-releases, a mais recente em 2026-12-30) e uma release `build-profile-1`.
- **[F]** O repositório declara que não contém imagem de disco, nem arquivos de programa, modelos, texturas ou sons do jogo: https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/README.md (seção de licença, linhas ~128–135).
- **[H]** O repositório descreve o método como reconstrução "from the original game's code" e lista o tópico `decompilation`. Não investiguei como isso foi feito e não é objeto desta pesquisa; a avaliação jurídica desse método fica para a revisão de licenciamento.

## 2. Licença

- **[F]** Código sob **GNU GPL v3** (campo `license` da API: GPL-3.0). Arquivo: https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/LICENSE
- **[F]** Bibliotecas e fontes mantêm licenças próprias, distribuídas em `assets/licenses/` e `assets/text/` (README, mesma seção).
- **[F]** Bibliotecas de texturas relevantes: xxHash v0.8.3, **BSD-2**, baixado em commit fixado e verificado por SHA-256 (CMakeLists.txt, linhas 566–574): https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/CMakeLists.txt#L566-L574
- **[F]** PCSX2 (`PCSX2/pcsx2`): licença **GPL-3.0** (consulta à API do GitHub em 2026-12-31). Como AoM também é GPL-3.0, copiar código do PCSX2 não seria incompatível com a licença do próprio AoM. Isso não resolve a licença do ShadowOfTheColossusPC, que fica para outra thread.
- **[F]** `tools/data/oss_allowlist.txt` (linhas 100–102) diz que os arquivos de mapa (`map_all.dds`, `map_bg.dds`, `smoke_rend_set.dds`) foram "drawn from scratch by Sad Origami, who allows it here". Ou seja, a permissão de Sad Origami citada pelo projeto cobre **apenas a arte do mapa**, não o pacote de texturas inteiro: https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/tools/data/oss_allowlist.txt#L100-L102

## 3. Requisito de disco: região PAL obrigatória (ponto crítico)

- **[F]** O projeto exige **apenas** o disco europeu PS2 **SCES-53326**. Texto literal: "No other release works." README: https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/README.md#L61
- **[F]** A documentação de primeira execução diz que outras versões (americana, japonesa, coleção PS3, demos) são recusadas: https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/docs_site/docs/play/first-start.md#L1-L4
- **[F]** Nos arquivos de `src/` procurei outros seriais de SotC e não encontrei nenhum além de `SCES-53326` (a única ocorrência de `SCUS` está em `src/gamecore/boot/st_mc_boot_chk.h`, linha 143, e refere-se ao ICO, não ao SotC).
- **Consequência para o fork:** a ISO americana do computador do usuário **não** é aceita pelo AoM. Para o objetivo de compatibilidade regional (seção 13 do projeto), AoM não serve como referência de dados para a ISO americana sem um disco PAL.

## 4. Como o AoM instala e aplica texturas de pacote

### 4.1 Instalação para o usuário final
- **[F]** Pacotes são adicionados por **Add from File** (arquivo `.zip`) ou copiados à mão para uma pasta `texture_packs`. Nomes e pastas livres dentro do zip; apenas arquivos `.png` e `.dds` com nome de chave PCSX2 são lidos. Fonte: https://github.com/awakening-of-mono/awakening-of-mono/blob/6f4b1cdef32b8e65c0515371287e4a24d7896959/docs_site/docs/play/enhancements.md#L338-L357
- **[F]** Um pacote "made for PCSX2 for SCES-53326" funciona sem alteração ("works out of the box"). Ver também `CHANGELOG.md` (linha 76) e `src/kernel/platform/settings_backend.h` (linha 325). Não há `map.json`, dump manual ou conversão feita pelo usuário.
- **[F]** Preparação única: o jogo cria cópias menores (mipmaps) de DDS comprimidos em `.prepared` dentro da pasta do pacote, com barra de progresso. Em celulares sem suporte a DDS, converte os arquivos uma vez. Fonte: enhancements.md, linhas 358–369.
- **[F]** Limite padrão de memória de vídeo para pacotes: 2048 MB (`texture_pack_vram` nas configurações), e texturas acima disso são desenhadas como originais (enhancements.md, final da seção).
- **[F]** Upscale de textura (xBRZ, Lanczos) é aplicado quando o pacote não tem a textura: enhancements.md, linha 196 e linha 375.

### 4.2 Identificação das texturas (o mais importante para o fork)
- **[F]** A chave de substituição é o **nome do arquivo** que o PCSX2 usa. Implementação em `src/manager/tex/texture_pack_key_backend.h` (244 linhas):
  - `Key` = hash da textura (`tex`), hash da CLUT (`clut`, só para T4/T8), `bits` (PSM, TW, TH) e região CLAMP opcional (`rw`, `rh`). Linhas 23–30.
  - `keyName` monta o nome: `<tex>-<bits>`, `<tex>-<clut>-<bits>` ou com `-r<W>x<H>-` para região CLAMP. Linhas 44–60.
  - `parseName` aceita as seis formas de `sscanf` do PCSX2, "na ordem do PCSX2", citando `GSTextureReplacements.cpp:200-267`. Linhas 62–96.
  - Hash de textura: **XXH3-64** sobre os texels **na disposição de blocos da memória GS** (swizzle, `columnTable32/8/4`). Linhas 140–204. Citação de `GSTextureCache.cpp:9154-9214`.
  - Hash de CLUT: **XXH3-64** sobre as 16 (T4) ou 256 (T8) entradas CT32 em ordem de índice, com troca de blocos de 8 entradas para T8. Linhas 206–225. Citação de `GSTextureCache.cpp:8873-8879`.
  - Chave final em `ntoKey` (linhas 231–241), calculada **em tempo de execução a partir do arquivo NTO2 do jogo** e da CLUT usada no desenho.
- **[F]** Resposta direta à pergunta da seção 6.1 do projeto: o nome não é hash do PNG. São hashes XXH3-64 dos dados da textura **no formato PS2/GS** (swizzled, em blocos), mais hash da paleta e os bits PSM/TW/TH. Para reproduzir o nome é preciso ter os dados originais do NTO2 do jogo e a CLUT usada no desenho.
- **[F]** O mesmo sistema tem outras regras: "The first file of a key wins (GSTextureReplacements.cpp:388)", em `texture_enhance_backend.h` linha 477, e pastas filhas são lidas em ordem.
- **[F]** O arquivo de referência em Python é `tools/hash_pcsx2_texture.py` (409 linhas). Dependências declaradas: `xxhash` e `numpy`. Ele declara que não modela **chaves de região CLAMP** nem **CLUTs de tempo de execução** (docstring, linhas 1–20). Essa é uma limitação que reduz a cobertura.
- **[F]** `CMakeLists.txt` (linha 1109) cita `tests/test_texpack_key.cpp` como teste que compara a chave C++ com o oráculo Python para todos os NTO2 dos arquivos de dados. Não li esse teste em detalhe nem o executei.
- **[H]** A docstring de `tools/hash_pcsx2_texture.py` afirma uma medição de 2026-10-30: **1006 de 1405** arquivos do pacote Sad Origami SCES-53326 "hit by key" contra os arquivos de dados do jogo. **Não verifiquei isso.** Não instalei numpy/xxhash e não rodei a ferramenta, o que estaria fora da regra de não instalar programas. Se verdadeiro, sobram ~399 arquivos sem correspondência, que podem estar nas categorias não modeladas (CLAMP, CLUT de tempo de execução) ou ser arquivos sem textura de jogo equivalente. Isso precisa ser reproduzido pela thread de análise de arquivos.
- **[F]** Consistência interna: os arquivos NTO2 vêm do disco do próprio jogador, em tempo de execução. O pacote nunca traz as chaves prontas; ele traz só nomes e imagens, e o jogo faz a correspondência sozinho. Isso é a versão "sem map.json" que o projeto quer no fork.

## 5. Gerenciamento de memória, cache e carregamento

- **[F]** Pacote é preparado uma vez e os resultados ficam em `.prepared` (ver seção 4.1). Código em `src/manager/tex/texture_pack_levels_backend.h` (650 linhas) e `texture_pack_install_backend.h` (635 linhas). Instalação feita em `.adding` e renomeada no fim, para evitar pacote pela metade.
- **[F]** Compressão para GPU sem BC: `texture_astc_encode_backend.h` e `texture_block_encode_backend.h` (ASTC/BC conforme o chip); `CMakeLists.txt` linha 222 ativa ASTC no Vulkan.
- **[F]** Limite de memória de vídeo para pacotes: 2048 MB padrão (ver 4.1).
- **[F]** Pacotes muito grandes são mantidos em memória de forma parcial em celulares sem leitura DDS, segundo o CHANGELOG (entrada da versão mais recente) e enhancements.md.
- **[L]** Não medi nada: sem execução, não há FPS, uso de memória ou tempo de preparação verificados aqui.

## 6. Pacote Sad Origami: permissões e uso

- **[F]** O AoM não distribui o pacote Sad Origami. Repositório sem arquivos de textura do jogo (README, seção de licença; MOD_POLICY.md "No game files").
- **[F]** A única permissão de Sad Origami citada no repositório é para os arquivos de **mapa** (ver seção 2).
- **[F]** Via busca web (resultado de busca, não página lida na íntegra): o pacote é vendido no Ko-fi (https://ko-fi.com/s/cd666fdf9d) e no Patreon (https://www.patreon.com/posts/shadow-of-129661469). Snippets dizem que a versão 4K é "PCSX2 Only", que o pacote foi feito para a versão PAL e que a versão NTSC (EUA) está em desenvolvimento.
- **[L] Não verificado:** tentei ler as duas páginas diretamente e ambas retornaram **HTTP 403** para leitura automatizada. Não consegui ver licença, termos de redistribuição, reenvio, permissão para mods ou o conteúdo de cada tier. Assim, **não é possível afirmar** se o pacote pode ser redistribuído, embutido, baixado pelo port ou referenciado por nome no fork.
- **Recomendação:** antes de qualquer distribuição, pedir a Sad Origami permissão escrita e confirmar os termos na página de venda, abrindo-a no navegador do usuário. Até lá, o fork não deve incluir nem baixar o pacote.

## 7. Comparação com o projeto (seção 7 do projeto, perspectiva deste item)

| Característica | Awakening of Mono (fato) |
|---|---|
| Identificação de texturas | Nome PCSX2 (XXH3-64 de texels em layout GS + hash de CLUT + bits PSM/TW/TH), calculado em tempo de execução |
| Algoritmo de hash | XXH3-64 (xxHash v0.8.3, BSD-2) |
| Dados utilizados | NTO2 do disco PAL do jogador, CLUT do desenho |
| Tratamento de paletas | Hash de CLUT (16 ou 256 entradas, troca de blocos no T8) |
| Substituição automática | Sim, pelo nome do arquivo; upscale como fallback |
| Cache / pré-processamento | `.prepared` com mipmaps; conversão em celulares |
| Memória | Limite 2048 MB de VRAM para pacotes, com fallback para originais |
| Compatibilidade Sad Origami | Declarada no CHANGELOG e docs ("works out of the box") para pacote PAL SCES-53326 |
| Região | Somente PAL SCES-53326 |

## 8. Hipóteses e itens a verificar em outras threads

1. **[H]** AoM reimplementou em C++ as regras de nome e hash do PCSX2, citando linhas específicas do PCSX2 (`GSTextureReplacements.cpp:200-267`, `:388`; `GSTextureCache.cpp:8873-8879`, `:9154-9214`). A thread do PCSX2 deve confirmar essas linhas no código-fonte do PCSX2 e comparar com o comportamento real.
2. **[H]** O número 1006/1405 da docstring do oráculo Python deve ser reproduzido com um disco PAL legítimo. Não foi reproduzido nesta pesquisa.
3. **[L]** Licença e permissão do pacote Sad Origami: não verificadas (403). Precisa de confirmação com o autor.
4. **[L]** Não li `tests/test_texpack_key.cpp` nem os arquivos de `src/manager/tex/texture_enhance_backend.h` linha a linha. Não validei o caminho de busca no tempo de execução.
5. **Conflito de região (crítico):** AoM e o pacote Sad Origami atual são para PAL; a ISO do usuário é americana. Isso afeta a meta de 100% de compatibilidade com o Sad Origami. A thread de análise de ISO/pacote deve checar se existe NTSC para o pacote (o snippet diz "in the works") e se a chave de textura depende de região. Nesta pesquisa não há evidência de que a chave seja igual entre regiões: o próprio AoM só suporta PAL e ainda assim exige que a chave `tex` coincida com o arquivo de dados do disco PAL, então diferenças de revisão NTO2 podem quebrar a correspondência. Isso é hipótese.

## 9. Arquivos produzidos

- Clone (somente leitura para esta pesquisa): `<workspace>\refs\awakening-of-mono` (~231 MB de `.git`)
- Este relatório: `<workspace>\research\RESEARCH_AWAKENING_OF_MONO.md`
- Nenhum arquivo temporário foi deixado no C:. O arquivo temporário de teste (`GSTextureReplacements.cpp` vazio) foi apagado em `<workspace>\tmp`.
