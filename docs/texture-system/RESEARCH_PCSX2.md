# Pesquisa: sistema de substituição de texturas do PCSX2

- **Data:** 2026-12-31
- **Código analisado:** `PCSX2/pcsx2`, branch `master`, commit `8ffb6c966903471082a6de9c0ea0f135d1d13f52` (clone raso em `refs/pcsx2`). Todas as linhas citadas são desse commit.
- **Versões antigas comparadas:** v1.7.2400, 2500, 3000, 3500, 4000, 4500, 5000, 5500, v2.0.0, v2.2.0, v2.4.0, v2.6.0, mais os commits citados na seção 8.
- **Marcação:** **[F]** fato lido no código, **[T]** fato confirmado por teste com a ISO e o pacote, **[H]** hipótese.
- Nada foi compilado, nenhum jogo foi executado. ISO e pacote foram abertos somente para leitura.

Abreviações: `TR` = `pcsx2/GS/Renderers/HW/GSTextureReplacements.cpp`, `TC` = `pcsx2/GS/Renderers/HW/GSTextureCache.cpp`, `HW` = `pcsx2/GS/Renderers/HW/GSRendererHW.cpp`.

## 1. Conclusão

1. O nome do arquivo **não** é hash do PNG. É `hash dos dados da textura no formato da GS` + `hash da paleta` + `região opcional` + `formato e tamanho`. **[F]**
2. Os dois hashes são **XXH3-64, semente 0, segredo padrão**. **[F][T]**
3. **A Estratégia A (reproduzir os identificadores no port) funciona para o hash da textura.** Só com os dados da ISO americana, sem emulador, foram reproduzidos os hashes de textura de **893 de 901** nomes comuns de 4 bits e de **63 de 63** nomes com região. **[T]**
4. O ponto em aberto é a **paleta**. Em 720 dos 901 nomes comuns a paleta certa está gravada logo depois da própria textura. Em 181 ela não foi encontrada na ISO como 16 cores cruas de 32 bits. **[T]** O motivo ainda é hipótese (seção 5).
5. **231 arquivos do pacote têm nome malformado** (`...-0000-3994.dds`) e o PCSX2 os ignora. O hash de textura de 229 deles é válido, então o port pode recuperá-los com uma regra segura (seção 7). **[F][T]**

## 2. Formato do nome

`CreateTextureName` (TR:162-178), `GetDumpFilename` (TR:274-338), formatos em TR:35-40. **[F]**

| Caso | Nome |
|---|---|
| Com paleta | `TEX-CLUT-BITS` |
| Sem paleta | `TEX-BITS` |
| Com paleta e região | `TEX-CLUT-rLxA-BITS` |
| Sem paleta e com região | `TEX-rLxA-BITS` |
| Região antiga (só leitura) | `TEX[-CLUT]-r<hex de 64 bits>-BITS` |

- `TEX` e `CLUT`: hexadecimal minúsculo de 64 bits, **sem zeros à esquerda**. Compare como número, nunca como texto.
- `L` e `A` (região): decimal. Eixo sem região vale 0.
- `BITS`: 8 dígitos hexadecimais, com zeros à esquerda.
- Dump de mipmap acrescenta `-mipN`. O leitor **não** aceita `-mipN`: exige `.` logo após `BITS` (TR:200-267). Mipmaps de substituição só vêm de dentro do DDS.

### Campo BITS (TR:53-66)

| Bits | Campo |
|---|---|
| 0-5 | PSM (formato de pixel) |
| 6-9 | TW (log2 da largura) |
| 10-13 | TH (log2 da altura) |
| 14 | Sempre 0. Era TCC até março de 2024, e o leitor zera esse bit |
| 15-22 | TEXA.TA0 |
| 23 | TEXA.AEM |
| 24-31 | TEXA.TA1 |

Os campos TEXA só são preenchidos em formatos diretos de 16 ou 24 bits (`psm.pal == 0 && psm.fmt > 0`, TC:9487). Em texturas com paleta e em PSMCT32 são 0. Exemplo: `00001dd4` = PSMT4 (0x14), 128x128.

## 3. Hash da textura (`TEX`)

`HashCacheKey::Create` (TC:9481-9513) e `HashTextureLevel` (TC:9350-9410). Um único estado XXH3 é zerado, recebe os bytes do nível base (e dos mipmaps, seção 6) e é finalizado uma vez. Nenhum registrador, dimensão ou separador entra no hash. Hash em partes e de uma vez só dão o mesmo resultado. **[F][T]**

Há dois caminhos. O expandido é usado quando (TC:9371):

```text
largura < bloco.x  OU  altura < bloco.y  OU  psm.fmsk != 0xFFFFFFFF
OU  região.MaxX > 0  OU  região.MinY > 0
```

| Formato | PSM | Bloco | Caminho sem região |
|---|---|---|---|
| PSMCT32 | 0x00 | 8x8 | Blocos, se >= 8x8 |
| PSMT8 | 0x13 | 16x16 | Blocos, se >= 16x16 |
| PSMT4 | 0x14 | 32x16 | Blocos, se >= 32x16 |
| CT24, CT16, CT16S, T8H, T4HL, T4HH, Z24, Z16, Z16S | - | - | Sempre expandido |

(Tabela de formatos: `GSLocalMemory.cpp:61-79, 177-239`.)

### 3.1 Caminho de blocos (TC:9395-9409)

Os bytes são os da **memória da GS, ainda embaralhados (swizzled)**: blocos de 256 bytes, percorridos em linhas de blocos, da esquerda para a direita e de cima para baixo. Dentro do bloco, bytes 0 a 255 na ordem da memória.

- PSMT4 128x128: 4x8 blocos, 8.192 bytes, com dois texels por byte.
- `TBP0` e `TBW` não entram no hash. Só decidem onde os blocos são lidos.

### 3.2 Caminho expandido (TC:9371-9394)

Linhas de cima para baixo, sem preenchimento:

- Com paleta: **1 byte por texel**, o índice (0-15 ou 0-255), inclusive em PSMT4.
- Sem paleta: 4 bytes por texel (RGBA de 32 bits), com a expansão de alfa por TEXA em 16 e 24 bits.

### 3.3 Peculiaridades a copiar para ser idêntico

1. **Deslocamento sem escala (TC:9383-9384).** Em região com X inicial fora do alinhamento de bloco, o recuo à esquerda é somado em bytes sem multiplicar por 4 nos formatos diretos. Em formatos com paleta não há efeito. **[F]**
2. **Teste assimétrico de região (TC:9371).** Região só em Y começando em 0 continua no caminho de blocos e inclui os blocos parciais inteiros. **[F]**

Nenhuma das duas aparece no pacote Sad Origami: as 63 regiões são de PSMT4 e foram reproduzidas. **[T]**

## 4. Região

`SourceRegion::Create` (TC:9278-9326), a partir do registrador CLAMP, por eixo. **[F]**

| Modo | Condição | Intervalo |
|---|---|---|
| REGION_CLAMP | `MAX >= MIN` e (`MAX-MIN+1 < tamanho` ou `MAX >= tamanho`) | `[MIN, MAX+1)` |
| REGION_REPEAT | `MIN != 0`, `n = (MIN\|MAX)-MAX+1`, e (`n < tamanho` ou (`MAX != 0` e `n <= tamanho`)) | `[MAX, (MIN\|MAX)+1)` |

- O nome leva **só largura e altura** da região. A posição não aparece, mas muda os texels lidos e portanto o hash.
- TW/TH no nome continuam os da textura inteira.
- O formato antigo guarda `minX, maxX, minY, maxY` em 4 campos de 16 bits (do menos para o mais significativo). O leitor converte para largura e altura (TR:225-245). Os 63 nomes com região do pacote usam esse formato, e as coordenadas dizem exatamente qual recorte foi usado.
- **Outras duas origens de região:** `UserHacks_EstimateTextureRegion`, desligado por padrão (HW:3488-3505, `Pcsx2Config.cpp:1164`), e dedução a partir de uploads recentes quando o CLAMP é CLAMP/CLAMP (TC:6752-6785). A segunda foi apontada pelo Codex e conferida no código. Ela depende do histórico de desenho, então o mesmo recurso pode ganhar nome com região em versões que têm esse trecho (seção 8).

## 5. Hash da paleta (`CLUT`)

`PaletteKeyHash` (TC:9069-9075), paleta vinda de `GSClut::Read32` (`GSClut.cpp:364-417`). **[F]**

- XXH3-64 de uma vez sobre **16 cores (64 bytes)** em formatos de 4 bits ou **256 cores (1.024 bytes)** em 8 bits.
- Cada cor: R, G, B, A, na **ordem dos índices**, incluindo entradas não usadas.
- **Alfa na escala do PS2** (0x80 = opaco), sem conversão.
- Paleta de 32 bits (CT32/CT24): palavras cruas, a partir de `16*(CSA & 15)`.
- Paleta de 16 bits: expandida para 32 (`componente << 3`), com alfa vindo de TA0/TA1/AEM (`GSClut.cpp:866-904`). O TEXA muda o hash sem aparecer no nome.
- Em 8 bits com CSM1, a paleta gravada precisa da troca das entradas 8-15 com 16-23 em cada grupo de 32.

### Resultado com a ISO **[T]**

| Nomes PSMT4 comuns | Quantidade |
|---|---|
| Textura e paleta reproduzidas a partir do mesmo arquivo do jogo | 720 |
| Textura reproduzida, paleta não encontrada na ISO | 173 |
| Nem textura nem paleta encontradas | 8 |
| **Total** | **901** |

Das 1.064 paletas distintas de 16 cores do pacote, 736 foram encontradas e 328 não. A busca cobriu os 8 blocos de 64 bytes após os pixels de cada textura e a ISO inteira a cada 4 bytes, limitada a 16 cores de 32 bits com alfa até 0x80. As ausentes se concentram em `World/Particles` (184 arquivos) e `World/Plants` (83).

**[H]** Explicações possíveis, não testadas:

- Paletas alteradas em tempo de execução (tingimento, desvanecimento).
- Paletas de outra região: `Credits.txt` do pacote agradece a "Txori" pela ferramenta que converteu o pacote de EU para US.
- Paletas guardadas em outro formato ou comprimidas.

**O port não deve ignorar a paleta por conta própria.** Uma mesma textura pode ter várias versões que só diferem por ela. Um casamento só por `TEX` + tamanho seria aceitável apenas quando houver um único candidato, e precisa de validação visual.

## 6. Mipmaps e configurações que mudam o nome

HW:3393-3480, `GSState.cpp:6777-6785`, TC:9498-9508. **[F]**

- O mipmap só entra no hash quando `HWMipmap` está ligado e o desenho o usa (`MXL > 0`, `MMIN` de 2 a 5, LOD máximo > 0). Aí os níveis de `b` até `min(MXL, 6)` são somados ao mesmo hash.
- `b` é o nível escolhido pela distância. Se `b > 0`, o nome passa a usar tamanho e dados daquele nível. **A mesma textura pode ter nomes diferentes conforme a câmera.**
- O padrão atual é `HWMipmap = true` (`Pcsx2Config.cpp:757`).
- A imagem "PCSX2 Recommended Settings" do pacote manda usar **Mipmapping: Off**. **[T]** Isso combina com o teste: os 893 hashes foram reproduzidos **só com o nível 0**.

**Para o port:** calcular a chave sempre pelo nível 0 e ignorar LOD.

`GPUPaletteConversion` não muda o nome: com substituição ligada o hash da paleta é sempre calculado (TC:7187-7189).

## 7. Nomes malformados no pacote

231 imagens têm a forma `TEX-CLUT-0000-XXXX.dds|png`. Nenhum dos seis formatos do leitor casa: após `%08x` ler `0000`, o próximo caractere é `-` e não `.` (TR:250-256). O PCSX2 as ignora em silêncio. **[F]**

| Valor no nome | Tamanho real na ISO | BITS correto | Arquivos com textura reproduzida |
|---|---|---|---|
| `2214` | 256x256 | `00002214` | 107 |
| `3994` | 64x64 | `00001994` | 66 |
| `3dd4` | 128x128 | `00001dd4` | 31 |
| `3554` | 32x32 | `00001554` | 12 |
| `3114` | 16x16 | `00001114` | 12 |
| `39d4` | 128x64 | `000019d4` | 1 |

O bit 0x2000 está ligado a mais. Em `2214` ele já fazia parte do valor. **[T]** Origem provável: a ferramenta de conversão EU para US. **[H]**

Regra segura para o port: aceitar essa forma e **tirar o tamanho da textura do jogo**, não do nome. Exigir `TEX` e `CLUT` iguais e PSM igual. Dos 231, 75 têm textura e paleta confirmadas no mesmo arquivo do jogo, 6 têm a paleta em outro ponto da ISO, 148 têm só a textura e 2 não foram checados (são de 8 bits).

Há mais 3 imagens fora do padrão: duas capturas de configuração e um arquivo com ` 0` a mais no nome.

## 8. O esquema mudou entre versões?

| Quando | Commit | Mudança | Afeta nomes? |
|---|---|---|---|
| 2022-02-24 | `5a25cc171d` | Criação do sistema | - |
| 2022-06-26 | `efc09a7b47` | Formatos com `fmsk` parcial (T8H, T4HL, CT24, CT16...) passam a ser expandidos | Sim, esses formatos |
| 2023-02-09 | `7d08a54ad9` | Entram as regiões; formatos diretos expandidos passam a somar 4 bytes por texel; deixa de zerar o hash a cada nível de mipmap | Sim: regiões, diretos expandidos e texturas com mipmap |
| 2024-03-10 | `4fef86a635` | Sai o bit TCC; região vira `rLxA` | Sim, mas o leitor converte os antigos |
| 2024-03-10 | `d28ba0e53c` | TBW sai da chave interna | Não |
| 2024-05-21 | `115d83a02e` | Mipmap vira liga/desliga, com o completo como padrão | Indiretamente (seção 6) |
| 2026-10-07 | `bb78a1e250`, `d3d48a757b` | Leitura de pacotes `.zip` | Não |

**Estável desde o início:** PSMT4, PSMT8 e PSMCT32 sem região, sem mipmap e com pelo menos um bloco de tamanho, além do hash da paleta. **[F]** É o caso de quase todo o pacote.

**Mudança recente:** a região deduzida por upload recente (seção 4) **não existe na v2.6.0** e existe no commit analisado. O commit exato não foi localizado. Uma versão atual do PCSX2 pode, portanto, gerar nomes com região que a v2.6.0 não gera. Não use dumps de versões diferentes como se fossem equivalentes. **[F]**

## 9. Carregamento, cache e transparência (referência de projeto)

- **Pasta:** `textures/<serial>/replacements/`, busca recursiva, ou `textures/<serial>.zip` (TR:395-480). Serial do pacote: `SCUS-97472`.
- **Duplicados:** vale o **primeiro encontrado** (`emplace`, TR:388). É nisso que se apoia a pasta `Mods` do pacote, que o próprio pacote diz ter prioridade.
- **Formatos:** PNG de 8 bits RGB/RGBA; DDS BC1, BC2, BC3, BC7 e RGBA/RGB sem compressão (`GSTextureReplacementLoaders.cpp`).
- **Alfa:** o dump grava o alfa na escala do PS2 e o carregador não converte. PNG sem alfa recebe 0x80 (opaco). **O port precisa tratar 0x80 como 1,0 nas substituições**, inclusive em BC3/BC7.
- **Assíncrono:** uma thread de trabalho com fila de prioridade; a textura original aparece até a substituta ficar pronta e ser trocada (TR:547-595, 734-782, 854-883).
- **Memória:** imagens decodificadas ficam em RAM **sem limite nem descarte** (`s_replacement_texture_cache`). O cache de GPU descarta entradas sem uso após 30 ciclos e tem teto de 800 entradas, sem limite em bytes (TC:7343-7393). Isso não serve para a Iris Xe com 16 GB: o port precisa de limite em bytes e LRU próprios.
- **Mipmaps:** DDS comprimido sem mipmaps não ganha mipmaps automáticos (TR:814-832).
- **Animadas e dinâmicas:** não há tratamento especial. Cada conteúdo diferente gera outro hash e, portanto, outro arquivo.
- **Colisões:** não há detecção. O PCSX2 confia nos 128 bits mais tamanho e formato.

## 10. O que o port precisa preservar

Para cada textura desenhada:

1. Índices originais (ou texels crus) do nível 0, **antes** de aplicar paleta ou converter para RGBA.
2. PSM, TW e TH originais.
3. A paleta efetiva em 32 bits, com alfa do PS2, na ordem dos índices, **como usada no desenho**.
4. O registrador CLAMP, para as regiões.
5. TEXA, só para formatos de 16/24 bits e paletas de 16 bits.

Não é preciso `TBP0`, `TBW` nem VRAM emulada, desde que a textura esteja completa.

```text
idx  = índices do nível 0, linha a linha
se há região:             bytes = recorte de idx, 1 byte por texel
senão se menor que bloco: bytes = idx, 1 byte por texel
senão:                    bytes = idx reembaralhado em blocos da GS
TEX  = XXH3_64(bytes)
CLUT = XXH3_64(16 ou 256 cores RGBA de 32 bits)
BITS = PSM | TW<<6 | TH<<10          (com paleta ou CT32)
```

No disco, os pixels PSMT4 aparecem de duas formas, conforme o bit 24 do campo em 0x1C do cabeçalho NTO2. **[T]**

- **Bit 0:** índices em ordem linear. É preciso embaralhar para o layout PSMT4.
- **Bit 1:** dados prontos para upload como PSMCT32 com metade da largura e um quarto da altura. É preciso reproduzir esse upload e ler os blocos na ordem PSMT4.

O TEX pode ser pré-calculado por textura e guardado em cache. A paleta deve ter o hash refeito quando mudar.

## 11. Licença

- PCSX2 atual: **GPL-3.0-or-later** (`COPYING.GPLv3` e cabeçalho SPDX em TR e TC). **[F]**
- Até a v2.0.0 esses arquivos eram **LGPL-3.0-or-later**. A troca foi no commit `132431b7c8` (2024-07-30); a v2.2.0 já é GPL. **[F]**
- xxHash 0.8.3: **BSD de 2 cláusulas** (`3rdparty/include/xxhash.h`). Pode ser usada com o aviso de copyright. **[F]**
- O arquivo `LICENSE` do clone em `refs/sotc-pc` traz a **GPL versão 3**. Se essa for mesmo a licença do port, código do PCSX2 é compatível, mantendo avisos e a GPL no resultado. A confirmação da licença do port fica com a thread do fork.

**Recomendação:** escrever implementação própria. O algoritmo cabe em poucas dezenas de linhas, e as tabelas de layout da GS são fatos do hardware documentados no manual da Sony. Usar só a xxHash como dependência. Isso evita herdar código do emulador e facilita a revisão. Isto é leitura técnica, não parecer jurídico.

## 12. Conferência com o Awakening of Mono

Comparado com `texture_pack_key_backend.h` (commit `6f4b1cdef32b8e65c0515371287e4a24d7896959`), a pedido do coordenador. **[F]**

- **Correto:** XXH3-64, os seis formatos de nome, blocos embaralhados, índices expandidos em texturas pequenas, 16/256 cores e a troca do CSM1.
- **Citações:** `TR:200-267` e `TR:388` conferem. `GSTextureCache.cpp:9154-9214` e `8873-8879` apontam para outro trecho neste commit: as funções estão em 9350-9410 e 9069-9075. O conteúdo descrito bate, provavelmente a citação é de outro commit.
- **Diferença:** ele usa o caminho expandido para toda região, sem a exceção da seção 3.3 (só Y a partir de 0). Também só trata PSMCT32, PSMT8 e PSMT4. Nada disso afeta o que foi testado do pacote.
- Ele também rejeita os 231 nomes malformados, pois segue o leitor do PCSX2.

## 13. Verificação independente

- **Codex CLI 0.180.0-alpha.5.1:** leitura independente do código, em modo somente leitura, sem receber estas conclusões. Concordou em formato, bits, XXH3, ordem dos bytes, paleta, mipmaps, TBP0/TBW, regiões e nas duas peculiaridades da seção 3.3. Acrescentou a região deduzida por upload recente. Nenhuma divergência. Texto completo em `pcsx2_key_check/codex_review.md`.
- O Codex **não** revisou o teste com a ISO nem este documento.
- **Teste com dados reais:** scripts em `pcsx2_key_check/`, resultado por arquivo em `PCSX2_KEY_CHECK.csv` (1.193 nomes PSMT4).

| Teste | Resultado |
|---|---|
| Textura, nomes PSMT4 comuns | 893 de 901, tamanho igual ao do nome em todos os 893 |
| Textura, nomes com região | 63 de 63 |
| Textura, nomes malformados | 229 de 231 |
| Textura e paleta juntas, nomes comuns | 720 de 901 |
| PSMCT32 | 2 de 2 |
| PSMT8 | 3 de 7, as 3 também com paleta |

O teste de PSMT8 não tratou as texturas gravadas já embaralhadas, o que pode explicar as 4 ausentes. **[H]**

## 14. Limites e próximos passos

1. Descobrir a origem das 328 paletas ausentes. É o maior risco para a meta de 100%. Caminho sugerido: registrar as paletas efetivas no port durante o jogo e comparar com o CSV.
2. Investigar os 8 nomes comuns sem textura correspondente.
3. Não houve comparação com um dump real do PCSX2 nem teste visual. A prova aqui é a igualdade dos hashes de 64 bits.
4. Mipmaps, formatos de 16/24 bits e as peculiaridades da seção 3.3 foram só lidos no código, não testados.
