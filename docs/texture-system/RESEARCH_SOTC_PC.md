# ShadowOfTheColossusPC: texturas, ponto de integração e licença

Pesquisa da seção 6.2 do briefing. Data: 2026-12-31.
Só leitura de código e testes offline sobre a ISO americana e o ZIP do pacote. O port **não** foi compilado nem executado nesta pesquisa.

Marcação usada: **[F]** fato lido no código ou medido; **[H]** hipótese, ainda sem teste em execução.

## 1. Resposta curta

1. **[F]** O port ainda tem todos os dados originais do PS2 em `texSource()`, dentro de `decodedTexture()` (`game/overrides/sotc_native.cpp:708-758` e `952-1167`). Ali existem ao mesmo tempo os índices ou pixels de todos os níveis, a paleta ativa, o formato, a largura, a altura e os mipmaps. O passo seguinte, `decodeTexture()` (`762-877`), aplica a paleta e perde os índices.
2. **[F]** O encaixe de menor mudança é `applyReplacement` (`sotc_native.cpp:1094-1097`). Ele já roda só quando a textura não está em cache, já recebe `src` (o `TexSource`) e já cai na textura original se a substituição falhar.
3. **[F]** Calculando o nome do PCSX2 a partir desses mesmos dados na ISO, **1.106 das 1.203 imagens do Sad Origami** tiveram o hash de pixels e o de paleta reproduzidos. Isso é cobertura de identificador, não validação visual.
4. **[F]** Hoje o port aceita pacotes do PCSX2 só com trabalho manual: exige dumps do PCSX2 e exports do port, e casa os dois por pixels idênticos.
5. **[F]** Três limites pesam no Iris Xe: no desktop a leitura e a decodificação do pacote ocorrem na thread do jogo por padrão; todo DDS vira RGBA8 na CPU; e não há orçamento de memória de textura por padrão no desktop.
6. **[F]** O port é GPL-3.0. O PCSX2 é GPL-3.0+. Reuso de código com os avisos preservados é compatível. O launcher (`tools/desktop`) é MIT e não deve receber código GPL.

## 2. Repositório e versão analisada

| Item | Valor |
|---|---|
| Oficial | https://github.com/GenissonEmilio/ShadowOfTheColossusPC |
| Commit | `b06394888d0b4c906f7034771782749ea8fd6231` (tag v1.2.46, 2026-12-30) |
| Clone de leitura | `<workspace>\refs\sotc-pc` |
| PCSX2 comparado | `8ffb6c966903471082a6de9c0ea0f135d1d13f52`, em `refs\pcsx2` |
| Base declarada | HenryKun55/celosia e ran-j/PS2Recomp (`README.md:553-573`) |

Os números de linha abaixo valem para esses commits. `nr/` abrevia `PS2Recomp/ps2xRuntime/src/lib/native/`.

## 3. Arquitetura em uma página

- **[F]** Recompilação estática do executável de PS2 (PS2Recomp), com um renderizador nativo em C++: OpenGL e Vulkan no desktop, GLES no Android.
- **[F]** O renderizador nativo lê modelos, texturas e listas 2D direto da RAM do jogo e não emula o GS para desenhar. Com ele ativo, a memória local do GS não é escrita (`gs_frontend.cpp:1676`, `GS::skipRaster`). **Por isso a memória emulada do GS não serve como fonte do hash; a RAM do jogo serve.**
- **[F]** Launcher em Python/GTK (`tools/desktop`), que prepara os dados, guarda as opções e inicia o jogo com variáveis de ambiente.

### Caminho de uma textura

```text
recurso NTO2 na RAM do jogo
  -> texture() 605-615               memo por quadro
  -> decodedTexture() 952-1167       lê o cabeçalho, calcula a chave nativa
       -> hasTexture(chave)?         se sim, termina aqui
       -> texSource() 708-758        <== dados originais completos: calcular o ID do PCSX2 aqui
       -> applyReplacement 1094      <== encaixe da substituição automática
       -> decodeTexture() 762-877    índices + paleta viram RGBA8 (índices perdidos)
  -> native_renderer::uploadTexture  GL ou Vulkan, sempre RGBA8
```

Quem chama `texture()`: modelos (`surfaceTexture`, 1338-1346), HUD, menus e legendas (2764, 2770), crina (3933), malhas e tecidos (4066, 4077) e partículas (4621). **[F]**

Ficam fora desse caminho: a fonte da versão PAL (2629-2639) e a máscara gerada da morte do colosso (3446-3470). **[F]**

## 4. O que existe em `TexSource`

Cabeçalho `NTO2` (`sotc_native.cpp:952-1055`): **[F]**

| Deslocamento | Conteúdo |
|---|---|
| +0x00 | `NTO2` |
| +0x0C | registro de trabalho, de onde sai a paleta ativa |
| +0x14 | posição dos pixels |
| +0x18 | posição da paleta do arquivo |
| +0x1C | PSM (bits 0-5), níveis (12-15), log2 da largura (16-19), log2 da altura (20-23) |
| +0x1F | um bit de swizzle por nível |

`struct TexSource` (655-661) guarda PSM, largura, altura, níveis, bits de swizzle, a paleta de até 256 cores **já na ordem dos índices** (CSM1 desfeito) e os bytes de todos os níveis.

Condições: **[F]**
- Só PSMCT32 (0x00), PSMT8 (0x13) e PSMT4 (0x14), até 1024x1024 (linha 958).
- A paleta vem de `textureClut()` (623-649): primeiro a ativa em memória, depois a do arquivo. Isso é o correto para o PCSX2, que também usa a paleta ativa.

### Como o PCSX2 forma o nome

`HashTEX0[-HashCLUT][-região]-bits`, com XXH3 de 64 bits. **[F]** (`GSTextureCache.cpp` 9069-9075, 9278-9326, 9350-9410, 9481-9513; `GSTextureReplacements.cpp` 53-65, 200-267)

| Parte | Entrada do PCSX2 | De onde sai no port |
|---|---|---|
| Hash de pixels | blocos de 256 bytes do GS em ordem raster; texturas menores que um bloco em qualquer dimensão usam texels expandidos | `TexSource`, refazendo o arranjo em blocos |
| Hash de paleta | 16 ou 256 cores de 32 bits na ordem dos índices | `TexSource::palette`, direto |
| Bits | PSM, TW, TH e TEXA | cabeçalho; TEXA só importa para formatos que a textura use |
| Região | recorte definido por CLAMP no desenho | não preservado hoje, exceto barra de vida |

- **[F]** As tabelas de blocos e colunas do GS já existem no port: `src/lib/gs/ps2_gs_memory.cpp:45-192`. Não é preciso copiá-las do PCSX2.
- **[F]** Não há xxHash no repositório. A biblioteca é BSD-2; também cabe uma implementação própria pequena.
- **[F]** Com mipmap ativo, o PCSX2 parte do nível usado no desenho; com `HWMipmap`, junta também os níveis seguintes (`GSRendererHW.cpp:3397-3407,3455-3480,3605`). Então a mesma textura pode ter mais de um nome. No Sad Origami nenhum nome precisou disso: todos os que bateram usam só o nível 0.

## 5. Teste dos identificadores

Método: ler todos os `NTO2` da ISO americana, calcular os nomes e comparar com o pacote. ISO e ZIP abertos só para leitura.

- **[F]** 27.700 ocorrências de `NTO2`, todas sem compressão, resultando em 1.350 texturas únicas: 1.281 PSMT4, 67 PSMT8 e 2 PSMCT32.
- **[F]** O pacote tem 1.203 imagens em `SCUS-97472/replacements`: 1.016 DDS e 187 PNG.

| Resultado | Imagens |
|---|---:|
| Nome completo idêntico | 754 |
| Região: pixels e paleta reproduzidos | 63 |
| Pixels e paleta certos; campo final do nome diferente | 50 |
| Paleta reproduzida ao simular a animação de paleta do jogo | 239 |
| **Subtotal com pixels e paleta reproduzidos** | **1.106** |
| Pixels certos, paleta não encontrada | 88 |
| Pixels não encontrados no disco | 8 |
| Nome ilegível | 1 |
| **Total** | **1.203** |

Conferência cruzada: além do Codex (seção 10), a tabela `SAD_ORIGAMI_INDEX.csv`, feita por outra frente do projeto com scripts próprios, chega aos mesmos 754 exatos, 63 regiões e 8 não encontrados.

### O que isso ensina

1. **[F]** A maior parte das paletas ausentes no disco é **gerada pelo jogo** (seção 5.1).
2. **[F]** Restam 88 arquivos sem paleta explicada pelos dados do disco americano (seção 5.1).
3. **[F] Nomes fora do padrão.** 231 arquivos terminam em `0000-xxxx` em vez de oito dígitos hexadecimais. **[H]** Pela leitura do analisador, o próprio PCSX2 os ignoraria. Destes, 211 têm pixels e paleta reproduzidos e 20 não.
4. **[F]** Entre os 971 nomes que o PCSX2 aceita, 895 foram reproduzidos e 76 não.
5. **[F]** As 63 regiões usam o formato antigo, que traz as coordenadas do recorte no próprio nome. Dá para compor a região sobre a textura inteira sem conhecer o CLAMP do desenho.

### 5.1 Paletas alteradas durante o jogo

Esta seção responde à dúvida deixada em `RESEARCH_PCSX2.md` sobre as paletas ausentes no disco. Aqui são 327 arquivos.

**Onde está a paleta efetiva. [F]** No ponteiro `*(NTO2 + 0x0C) + 0x0C`, na RAM do jogo. É a paleta que o jogo envia ao GS, e `textureClut()` (`sotc_native.cpp:617-649`) já a escolhe para decodificar e para a chave. A paleta do arquivo é só o recurso reserva. O cálculo do ID do PCSX2 deve usar `TexSource::palette`, que vem daí.

**Quem altera a paleta. [F]**
- `texAnim` (`0x010A9EA8`, reescrita em `decomp_texanim.cpp:268-383`): gira uma faixa da paleta e mistura com o passo seguinte. Os parâmetros ficam no cabeçalho: faixa em +0x60 e +0x64, quadros por passo em +0x68, passo em +0x6C e mistura em +0x70.
- `texScaleClutAlpha`: grava uma cópia com alfa alterado (`docs/TRANSFER-PALETTE-FIDELITY.md`).

**Resultado da simulação de `texAnim` com os parâmetros do disco americano:**

| Grupo | Arquivos |
|---|---:|
| Reproduzidos | 239 |
| `hw_waterfall_1` (`7d2da85cf38e5d8a`) | 61 |
| `2ab499b40405f153` | 10 |
| `51765e5c9b8efc4d` | 9 |
| Seis texturas sem animação no cabeçalho | 8 |
| **Total** | **327** |

- **[F]** Na cascata, o disco americano só traz a faixa 9 a 15. Dos 61 nomes, 52 são reproduzidos pela mesma fórmula com as faixas 5 a 13 e 8 a 13, que não aparecem nesse cabeçalho no disco. Nenhum corresponde à faixa 9 a 15.
- **[H]** Esses 52 nomes podem vir de outra versão do disco ou de parâmetros trocados em execução. Se vierem de outra versão, não vão casar com o jogo americano, nem no PCSX2. Não os contei como reproduzidos.
- **[F]** Escalar só o alfa da paleta original, de 0 a 255, não explicou nenhum dos 88.

**Efeito no projeto:** o casamento tem de ser feito em execução. Um mapa gerado só a partir da ISO perderia essas variantes. Para fechar os 88, registrar no port as paletas efetivas dessas nove texturas durante o jogo.

## 6. Como o port faz hoje

### Chave nativa
- **[F]** `contentHash()` (504-529) cobre todos os níveis, a paleta ativa e o formato. `fullKey` (984-989) reduz a 58 bits e marca o bit 58.
- **[F]** Não é conversível para o nome do PCSX2 e muda com a paleta. Um mapa manual precisa de uma linha por estado de paleta.

### Substituição: `game/overrides/sotc_texture_mods.h`
- **[F]** `loadReplacement()` (409-446): sem mapa, procura `<id>.png` e depois `<id>.dds`; com mapa, só usa ids listados. Qualquer falha mantém a original.
- **[F]** PNG (187-234) e DDS BC1, BC2, BC3 e BC7 (236-283). Exige a mesma proporção da original. Limites: 4096 por lado, 64 MiB por arquivo (30-32).
- **[F]** `normalizeAlpha()` (180-185) reduz o alfa à escala do PS2, a menos que `SOTC_TEXTURE_MOD_ALPHA=gs`. Pacotes do PCSX2 precisam do modo `gs`; a escolha errada estraga a transparência.
- **[F]** O atlas de ícones de botões nunca é substituído (990-998, 1089).

### Dump
- **[F]** `dump()` (448-489) grava PNG do nível 0 com o id nativo, até 512 MiB por sessão, quando `SOTC_TEXTURE_EXPORT_DIR` está definido. `SOTC_TEXDUMP_DIR` grava RGBA bruto para diagnóstico.

### Mapa
O arquivo se chama **`texture-map.json`**, não `map.json`.
- **[F]** `prepare_manifest()` (`tools/desktop/texture_pack_import.py:257-306`): versão 1 ou 2, serial `SCUS-97472`, `textures: {id: caminho}` ou `[png, dds]`, e `alpha` na versão 2.
- **[F]** O launcher o converte num TSV (`encode_map`, 318-324), lido pelo jogo em `readReplacementMap()` (`sotc_texture_mods.h:334-392`), com limite de 50.000 linhas.
- **[F]** Para pacotes do PCSX2, `prepare_pcsx2()` (208-254) e `match_replacements()` (145-205) exigem dumps do PCSX2 e exports do port e comparam o SHA-256 dos pixels. **É esta etapa que o cálculo direto do nome elimina.**

### Cache e memória
| Ponto | Situação | Onde |
|---|---|---|
| Construção assíncrona | desligada por padrão no desktop; ligada em Android e Vita | `include/runtime/native_tuning.h:118`, `nr/native_renderer.cpp:84,92,204` |
| Textura pendente | o desenho é **pulado**, não usa a original | `nr/native_renderer.cpp:1376-1380` |
| Trabalhadores | uma thread, em fila | `nr/native_renderer.cpp:1064-1174` |
| Formato na GPU | sempre RGBA8 | `nr/native_renderer_gl.cpp:3240-3302`, `nr/vulkan/vk_backend.cpp:62,1954-1980` |
| Orçamento OpenGL desktop | 0, sem limite; `SOTC_GL_CACHE_MB` muda | `nr/native_renderer_gl.cpp:5053-5055` |
| Orçamento Vulkan desktop | não existe | `nr/vulkan/vk_backend.cpp:3404-3428` |
| Descarte | após 1.800 quadros sem uso | `nr/native_renderer_gl.cpp:5847+`, `vk_backend.cpp:64` |

**[F]** Medida do pacote: 1.015 DDS em BC3 (457 sem mipmaps), 91 imagens com lado 4096 e 315 com lado 2048. Só o nível 0 de tudo em RGBA8 ocupa 12,08 GiB. Em BC3 seria um quarto disso.

### Menu gráfico
- **[F]** Menu do jogo (`host_menu.cpp:53`, `293-323`) e opções em `tuningItems()` (`nr/native_renderer.cpp:341-446`): predefinições, escala de 0,5x a 8x, FXAA, filtro, detalhe de modelos e água. **Não há opção de pacote nem de qualidade de textura.**
- **[F]** No launcher, aba de texturas (`tools/desktop/main.py:1496-1642`): escolher pasta, desativar, exportar mapa e texturas. Vale só na próxima abertura do jogo.
- **[F]** A versão PAL tem os pacotes desativados pelo launcher (`tools/desktop/model.py:571`).

## 7. Integração proposta

**[H]** Esta seção é projeto. Nada foi implementado.

### Primeira entrega, a menor que resolve
1. **Um cabeçalho novo** (por exemplo `game/overrides/sotc_pcsx2_textures.h`), com três funções: ler nomes do PCSX2, indexar a pasta e calcular o ID de um `TexSource`.
2. **Uma alteração em `applyReplacement`**: primeiro o caminho atual (id nativo ou `texture-map.json`), depois o índice do PCSX2, por fim a original. Mantém os mods existentes.
3. **Índice só de nomes** na abertura, sem abrir imagens. O arquivo é lido quando a textura aparece.
4. **Launcher**: ao reconhecer `SCUS-97472/replacements`, passar a pasta e o alfa `gs`, sem pedir dumps.
5. **A chave nativa continua sendo a chave da GPU.** O ID do PCSX2 só escolhe o arquivo.
6. **Índices sem mexer no decodificador**: chamar `decodeTexture()` numa cópia com paleta identidade (`palette[i] = i`) devolve os índices.

### Regras de correspondência
- Exigir pixels, paleta e PSM/TW/TH iguais. Colisão ou duplicata vira diagnóstico, não escolha silenciosa.
- Nomes `0000-xxxx`: aceitar só quando pixels e paleta baterem, e registrar no relatório.
- Paleta não encontrada: manter a original e registrar. Não aplicar por aproximação.
- Regiões: compor sobre a original ampliada, usando as coordenadas do nome.

### Etapas seguintes, por ordem de efeito no Iris Xe
1. Ligar a construção assíncrona no desktop **junto com** o uso temporário da textura original. Ligar só `SOTC_ASYNC_BUILDS` deixa objetos fora da imagem por alguns quadros; `SOTC_HOLD_INCOMPLETE` atenua isso segurando a imagem anterior quando falta muita coisa (`nr/native_renderer.cpp:1466-1473`).
2. Enviar BC1/BC3/BC7 direto à GPU, com RGBA8 como alternativa.
3. Orçamento em bytes e descarte pela menos usada, em OpenGL e Vulkan.
4. Opção de qualidade (original, 1K, 2K, 4K), escolhendo o mipmap inicial. 457 DDS não têm mipmaps e exigiriam gerá-los.

### Riscos
| Risco | Tratamento |
|---|---|
| Paleta trocada entre dois desenhos no mesmo quadro: o memo de `texture()` (605-615) devolve a chave anterior sem reler a paleta | incluir a paleta no memo se um caso real aparecer |
| Paletas animadas geram muitas texturas 4K | reaproveitar arquivo entre chaves, limitar por bytes |
| Travadas ao carregar na thread do jogo | etapa 1 acima, medir tempo por quadro |
| Alfa com escala errada | comparar com o PCSX2 em vegetação, pelos e névoa |
| Regiões em HUD e menus | teste visual próprio |
| Hash custar tempo | calcular só quando falta em cache; medir com paletas animadas |

## 8. Testes existentes que ajudam

**[F]** `tests/native/texture_mods.cpp` (rodado por `tools/linux/test_texture_filters.sh` no CI), `tests/native/transfer_palette.cpp` e `tests/linux/test_graphics.py`. `SOTC_TEX_DECODE_CHECK=1` compara o decodificador com a versão de referência. Um teste novo pode usar texturas sintéticas, sem dados do jogo.

## 9. Licença

| Parte | Licença | Consequência |
|---|---|---|
| Port e `PS2Recomp/` | GPL v3 (`LICENSE`, `PS2Recomp/LICENSE`) | o fork e os binários distribuídos seguem GPL-3.0, com código-fonte |
| `tools/desktop` | MIT (`tools/desktop/LICENSE`) | não copiar código GPL para cá |
| PCSX2 | SPDX `GPL-3.0+` | reuso possível no lado GPL, mantendo avisos e autoria |
| xxHash | BSD-2 | compatível, manter o aviso |
| Trecho BC7 (bcdec) | MIT | já incluído no port |

- **[F]** Não encontrei no port uma declaração "ou posterior" fora do texto da licença. Tratar o conjunto como GPL-3.0 é o lado seguro.
- Recomendação: implementação própria, com o PCSX2 citado como referência do formato. É pequena e evita dúvida de procedência.
- Texturas, ISO e dumps não entram no repositório.
- Isto é leitura técnica, não parecer jurídico.

## 10. Verificação independente (Codex)

Feita com o Codex CLI (0.180.0-alpha.5.1), somente leitura, sem acesso às minhas conclusões numéricas além dos nomes e posições a conferir. Ele escreveu o próprio cálculo a partir dos dois repositórios.

**Teste numérico: 22 de 22 nomes da amostra reproduzidos**, incluindo três regiões e duas texturas de 32 bits.

| Conclusão | Veredito | Ressalva do Codex |
|---|---|---|
| Os dados originais existem em `TexSource` e os índices se perdem na decodificação | parcial | `SOTC_NATIVE_NOMIPS` guarda só o nível 0; o LOD do desenho não está ali |
| Hash de pixels por blocos do GS, sem depender de endereço | confirmado | as duas dimensões precisam alcançar um bloco |
| Hash de paleta em ordem de índice, igual a `TexSource::palette` | parcial | exige o mesmo conteúdo, arranjo CSM e banco |
| Mipmap pode gerar vários nomes | parcial | sem `HWMipmap`, só o nível base entra |
| A chave nativa não se converte em nome do PCSX2 | confirmado | |
| Paleta identidade devolve os índices | confirmado | usar o byte baixo |
| Desktop síncrono; pendente é pulado | confirmado | texturas alteradas no lugar ainda são decodificadas na hora |
| DDS vira RGBA8; sem orçamento padrão no desktop | confirmado | |
| Regiões 2D não são preservadas | confirmado | o PCSX2 reduz o recorte antigo a dimensões |

Nenhuma conclusão foi refutada; as ressalvas "parciais" não mudam o ponto de encaixe. O Codex apontou ainda dois riscos no código atual:
1. O memo por quadro pode ignorar troca de paleta entre desenhos (`sotc_native.cpp:605-614`). Conferi no código.
2. Um nível PSMT4 linear de 1x1 conta zero bytes na cópia, mas o decodificador lê um (`734-745`, `794-800`). Conferi a conta da cópia; não verifiquei se o jogo tem algum caso assim.

A licença, os testes da seção 5.1 e a conclusão sobre a memória do GS não passaram pelo Codex.

## 11. O que não foi verificado

- Nada foi visto na tela: nem alinhamento, nem transparência, nem desempenho.
- Os nomes não foram comparados com um dump novo do PCSX2, só com os nomes do pacote.
- A origem das 88 paletas (52 têm só a fórmula identificada) e dos 8 hashes de pixels sem origem conhecida.
- O comportamento da versão PAL e do Android com pacotes do PCSX2.
- O efeito real da construção síncrona no Iris Xe.

## 12. Como repetir os testes

Scripts e resultados em `research\sotc_pc\`: `check_ids.py` (nomes), `anim.py` e `allparams.py` (animação de paleta), `blend.py` (busca das faixas da cascata), `result.json` (resultado por arquivo), `sample.txt` (amostra) e `codex_review.md` (resposta completa do Codex). Precisam de Python com `numpy` e `xxhash`; recebem como argumentos a ISO, o ZIP e `ps2_gs_memory.cpp`. Os três últimos scripts leem `result.json` da pasta atual.
