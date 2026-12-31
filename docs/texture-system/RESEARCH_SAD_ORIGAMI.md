# Pacote Sad Origami e ISO americana

Data: 2026-12-31. Tudo foi lido sem alterar os originais em `<originals>`.
Marcas: **[F]** fato verificado, **[H]** hipótese, **[L]** limitação.

## Resumo

- **[F]** O pacote serve para a ISO americana local. Dos 1.203 arquivos de textura, 754 batem exatamente (hash dos texels, hash da paleta e bits) com texturas lidas do disco, e outros 378 batem no hash dos texels. Sobram 63 glifos de fonte (só a paleta bate) e 8 sem correspondência.
- **[F]** 231 arquivos usam um nome que o PCSX2 não carrega (`...-0000-2214` em vez de `...-00002214`), mas são identificadores de verdade: 27 deles batem exatamente com o disco.
- **[F]** Todas as correspondências exatas usam só o nível 0 da textura, o que é coerente com a recomendação do autor de desligar o mipmapping no PCSX2.
- **[L]** A correspondência foi calculada a partir dos arquivos do disco. Nada foi observado com o jogo rodando.

## 1. Arquivos disponíveis

| Arquivo | Tamanho (bytes) | O que é |
|---|---|---|
| `Shadow of the Colossus.iso` | 2.693.955.584 | Jogo, NTSC-U |
| `Full Texture Pack SadOrigin.zip` | 2.084.594.777 | Pacote (SHA-1 `04a0849ab11890cfbb2e893c32da9078d51685c7`) |
| `mods\` | 3 arquivos `.7z` | Mods opcionais (seção 4) |

## 2. ISO americana

| Item | Valor **[F]** |
|---|---|
| Serial | SCUS-97472 (`SYSTEM.CNF`: `BOOT2 = cdrom0:\SCUS_974.72;1`) |
| Região / vídeo | NTSC-U / NTSC |
| Revisão | `VER = 1.00` |
| Data do volume | 15/09/2005 17:05:40 |
| CRC32 | `2ed81371` |
| MD5 | `6d4a7a9d9c139a9d93db37538ba6d984` |
| SHA-1 | `bd5dcb38bc1a08b261accd1b53894ee4e934788f` |
| SHA-1 do ELF | `b715b3496aad6f7601a0ab8495acd1d151a1ff7b` |
| CRC do ELF no formato PCSX2 | `C19A374E` |

**[L]** Os hashes não foram conferidos no Redump: a conexão foi recusada e não achei outra fonte. Outras revisões americanas não foram comparadas.

### Arquivos no disco

Lista completa em `sad_origami\iso_files.csv`. Principais: `NICO.DAT` (2.667.340.678 bytes), `GAMECORE.XFF`, `MANAGER.XFF`, `KERNEL.XFF`, `STARTUP.XFF`, `SCUS_974.72`, `IOPRP300.IMG`, `SG2IOPM1.IRX` e as pastas `MODULES/` e `MODULES2/` (drivers `.IRX`).

### Onde estão as texturas

- **[F]** Em `NICO.DAT`, há 27.700 cabeçalhos `NTO2`, legíveis direto, sem descompactar. Eliminando repetidos, são 1.350 texturas: 1.281 PSMT4 (4 bits com paleta), 67 PSMT8 (8 bits) e 2 PSMCT32.
- **[F]** Tamanhos mais comuns: 128×128 (533), 64×64 (333), 256×256 (283). A maior é 512×512. Têm de 1 a 4 níveis de mipmap.
- **[F]** Cabeçalho usado na leitura (deslocamentos a partir de `NTO2`): `+0x14` posição dos pixels, `+0x18` posição da paleta, `+0x1C` palavra com PSM (bits 0-7), níveis (12-15), TW (16-19), TH (20-23) e flags de swizzle por nível (24-31). O acerto exato de 754 nomes confirma essa leitura.
- **[H]** Os `NTO2` ficam dentro de contêineres XFF agrupados por fase. Isso vem das ferramentas do Awakening of Mono (PAL) e não foi verificado no disco americano.
- **[L]** Não procurei texturas fora do `NTO2` (vídeos, efeitos de framebuffer).

## 3. Pacote Sad Origami

### Estrutura **[F]**

1.208 arquivos, 4,05 GB descompactados (2,08 GB no zip, deflate): 1.016 DDS, 189 PNG (187 texturas e 2 capturas de configuração), 2 TXT e 1 atalho `.lnk` (não aberto).

```
Texture Pack by SadOrigami/
  Credits.txt, PCSX2 *.png, PCSX2 Installation Video.lnk
  SCUS-97472/replacements/
    Mods/                 (só o texto de instruções)
    Texture Pack/{Characters, Colossi, Items, UI, World}/
```

Os 16 colossos têm pasta própria, mais `Fur and Details`. As datas das entradas do zip vão de 07/02/2025 a 26/12/2026. Não há número de versão, e só há uma versão disponível para comparar.

### Cobertura contra o disco americano **[F]**

| Categoria | Arquivos | Exato | Só texels | Só paleta | Nenhum |
|---|---|---|---|---|---|
| Characters | 138 | 137 | 1 | 0 | 0 |
| Colossi | 226 | 200 | 26 | 0 | 0 |
| Items | 11 | 10 | 1 | 0 | 0 |
| UI | 191 | 93 | 33 | 63 | 2 |
| World | 637 | 314 | 317 | 0 | 6 |
| **Total** | **1.203** | **754** | **378** | **63** | **8** |

Essa é a cobertura do pacote sobre os dados do disco. Não é cobertura observada em jogo nem validada visualmente. O detalhe por pasta está em `sad_origami\match_out.txt`.

Por que 378 batem só nos texels:

| Grupo | Arquivos | O que difere |
|---|---|---|
| Nome normal | 173 | Só a paleta |
| Nome normal | 1 | Só os bits (nome com defeito, `...-00001d48`) |
| Nome `-0000-` | 80 | Só a paleta |
| Nome `-0000-` | 50 | Só os bits |
| Nome `-0000-` | 74 | Paleta e bits |

- **[F]** Nos 124 casos `-0000-` com bits diferentes, a única diferença é o bit 13, ou seja, TH vale 8 a mais que no cabeçalho do disco (ex.: `00003994` no pacote, `00001994` no disco).
- **[H]** A paleta diferente vem de paletas alteradas em tempo de execução (fade, cor, partículas, plantas). O TH alterado vem do TEX0 que o jogo monta ao desenhar. O port precisa calcular paleta e bits no momento do desenho, não só a partir do arquivo.
- **[L]** Os 63 glifos (62 em `UI/UI/Characters` e 1 em `UI/Icons`) usam chaves de região, que a ferramenta de hash não modela.

Sem nenhuma correspondência:

- `UI/Icons/b3e1c694f469c7eb-...-00001554.png` e `f3692c9d50e36ea0-...-00001e14.png`
- `World/Canyon - Avion Arena/7e698a021781ad2-...`
- `World/Enviroment/282b728e76b96bab-...`
- `World/Particles/2c036d05ccc3036-...`
- `World/Plants/97d7e1fd36a27a90-...` e a mesma chave em `World/Ruins - Cenobia Arena`
- `World/Ruins - Cenobia Arena/880a8ba1d4ea33df-...`

### Identificadores e nomes

**[F]** Formatos (conferidos em `GSTextureReplacements.cpp` do clone em `refs\pcsx2`, commit `8ffb6c9`):

- `TEX0hash-CLUThash-bits.ext`
- `TEX0hash-CLUThash-rHEX-bits.ext` (formato antigo de região, 63 arquivos, todos PNG)

Os hashes são hexadecimais sem zeros à esquerda (14 a 16 dígitos). `bits` tem 8 dígitos: PSM (bits 0-5), TW (6-9), TH (10-13), TCC antigo (14), TA0, AEM e TA1 (15-31). No pacote, TA0, AEM e TA1 são sempre 0. Os PSM são 1.193 PSMT4, 7 PSMT8, 2 PSMCT32 e 1 inválido (nome com defeito).

Nos glifos, a região decodifica para 4×17 até 13×17 texels, e as PNG têm exatamente 8× esse tamanho.

**[F]** Nomes que o PCSX2 não carrega (232):

- 231 com `-0000-XXXX`: 93 em Plants, 76 em Particles, 29 em Enviroment, 25 em Distant Detail e 8 em outras pastas. O `sscanf` do runtime MSVC, com as strings de formato do PCSX2, rejeita esse nome. As versões v1.7.3000 e v2.0.0 usam as mesmas strings básicas. Não rodei o PCSX2 para confirmar.
- 1 nome quebrado: `Colossi/Fur and Details/903a0d69583e321d-fe671c108d555733-00005d484 0.dds`.

**[H]** Não sei se o autor desativou esses 231 de propósito ou se é erro de conversão (os créditos citam uma ferramenta de conversão EU para US). Antes de o fork carregá-los, vale validar visualmente.

### Formatos, resoluções, mipmaps **[F]**

- DDS: todos DXT5 (BC3). As 187 texturas PNG são RGBA8.
- Maior lado: 4096 em 91 arquivos, 2048 em 316, 1024 a 1152 em 344, 512 em 241, até 256 em 211.
- Escala sobre o original: quase sempre 4×, 8× ou 16× (também 2× e 32×). Nos nomes com TH alterado a razão vertical não faz sentido, porque o TH do nome não é a altura real.
- Só 63 PNG (glifos) não são potência de 2.
- Mipmaps: 559 DDS têm a cadeia completa e 457 só o nível 0. Não há arquivos `-mipN`.
- Memória com tudo residente: cerca de 4,74 GB (4,01 GB DDS e 0,73 GB PNG em RGBA). **[H]** Estimativa com limite de tamanho: cerca de 0,4 GB em 512, 1,3 GB em 1K e 3,2 GB em 2K. Carregar sob demanda é obrigatório no hardware de referência.

### Transparência

- **[F]** Canal alfa: 1.039 com gradiente, 100 uniformes em 128, 16 uniformes em 125 e 48 com dois valores.
- **[F]** Alfa máximo: até 128 em 288 arquivos, de 129 a 140 em 550, acima de 140 em 365.
- **[H]** O pacote está na escala do PS2 (128 = opaco), e valores pouco acima de 128 são ruído de compressão ou upscale. Tratar como alfa comum (255 = opaco) deixaria quase tudo meio transparente. Também não se deve cortar em 128 sem comparar visualmente.

### Duplicados e variantes **[F]**

- 15 identificadores carregáveis aparecem em mais de um arquivo, 14 deles com conteúdo diferente. O PCSX2 usa o primeiro que encontra (`emplace`), então o fork precisa de uma ordem de prioridade fixa.
- 11 grupos de arquivos idênticos byte a byte somam 91 cópias extras. Os maiores são dois conjuntos de plantas com várias paletas e uma só imagem. Deduplicar por conteúdo economiza memória.
- Mesma textura com paletas diferentes: 59 grupos, 438 arquivos, até 62 por grupo. São as variantes e animações de cor.
- Wander tem conjuntos Default, Damaged A, B, C, E e Possessed. Não há pasta Damaged D.

### Compatibilidade regional e Awakening of Mono

- **[F]** A pasta é `SCUS-97472` e a correspondência com o disco americano está acima. A captura `30fps Frame Cap` mostra as propriedades do jogo europeu (SCES-53326).
- **[L]** O pacote não foi comparado com um disco europeu. Não identifiquei arquivos exclusivos do Awakening of Mono.

### Recomendações do autor **[F]** (capturas no zip)

Vulkan, resolução interna 6×, **mipmapping desligado**, filtro bilinear forçado, anisotrópico 8×, preloading completo, carregamento assíncrono ligado, precache desligado, patch widescreen e EE a 180%. A segunda captura pede o `OPH Flag Hack` para limitar a 30 fps.

### Licença

**[F]** `Credits.txt` não traz licença nem autorização de redistribuição. O pacote não deve ser publicado sem permissão do autor.

## 4. Mods

Extraídos para `<workspace>\assets\mods`. Índice em `SAD_ORIGAMI_MODS_INDEX.csv`. Segundo o texto do pacote, cada pasta vai em `replacements\Mods\` e vence a textura igual do pacote.

| Mod | Conteúdo **[F]** | Relação com o pacote | Disco (exato / só texels) |
|---|---|---|---|
| Sunset Sky | 3 PNG (duas 1024², uma 64×32) | 3 nomes novos | 2 / 1 |
| Game Over Screens from the Remake | 3 variantes (Blue Eyes, No Eyes, Orange Eyes) com 16 DDS 2048² cada, mesmos 16 nomes | Substitui 16 arquivos de `UI/Screens` | 48 / 0 |
| Modern Minimalist Icons | 31 DDS e 2 PNG | Substitui 32 de `UI/Icons`, 1 nome novo | 18 / 15 |

- **[F]** Só uma variante de Game Over deve ser instalada por vez. O mod de ícones tem a mesma chave em `.dds` e em `.png`.
- **[H]** "Sunset Sky" troca o céu por um pôr do sol (pelo nome, não vi em jogo).
- **[H]** A vitória da pasta `Mods` no PCSX2 depende da ordem de enumeração (`Mods` vem antes de `Texture Pack`) somada ao `emplace`.

## 5. Implicações para o fork

1. Calcular a chave em execução: hash XXH3-64 dos texels do nível 0 no layout da GS, hash da paleta e bits PSM, TW e TH do desenho.
2. Aceitar os dois formatos de nome, e decidir sobre o `-0000-` depois de validar visualmente.
3. Definir prioridade fixa entre pastas (mods primeiro).
4. Gerar mipmaps para os 457 DDS sem cadeia, ou amostrar só o nível 0.
5. **[F]** O PCSX2 atual também lê `<serial>.zip` e usa só o nome de cada entrada. Ler o zip sem extrair é uma opção para o port.

## 6. Arquivos gerados

- `SAD_ORIGAMI_INDEX.csv`: uma linha por DDS ou PNG (caminho, SHA-1, partes do nome, formato, tamanho, mips, alfa, `pcsx2_parses`, `naming`, `iso_match`, `iso_offset` na ISO).
- `SAD_ORIGAMI_MODS_INDEX.csv`: o mesmo para os mods.
- `sad_origami\`: scripts, saídas e `venv` (Pillow, py7zr, numpy, xxhash). Ordem: `iso.py`, `analyze.py`, `match.py`, `stats.py`, `why_partial.py`, `facts.py`.
- `match.py` e `why_partial.py` importam `tools/hash_pcsx2_texture.py` do clone do Awakening of Mono (GPL-3.0). Nenhum código foi copiado, e o fork não deve copiá-lo sem resolver a licença.
