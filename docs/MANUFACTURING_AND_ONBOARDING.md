# Manufatura, Montagem Manual e Continuidade da Equipe — DAS V2.1

Este guia documenta os parâmetros exatos para fabricar a PCB **DAS V2.1**, as instruções práticas para **montagem 100% manual no laboratório da equipe** (chapa aquecedora + ferro de solda), diretrizes de integração mecânica na aeronave e o padrão de trabalho no KiCad 10 para novos membros do AeroDesign ITA.

---

## 1. Especificações de Fabricação da PCB (JLCPCB)

> **Pacote pronto para pedido (Gerbers ZIP + Drill + BOM de compra + POS):** disponível em [hardware/manufacturing/V2.1/](../hardware/manufacturing/V2.1/README.md) (validado com `ERC = 0` e `DRC = 0` no KiCad `10.0.1`).

Todos os valores abaixo correspondem exatamente ao configurado em `hardware/DAS_V2.kicad_pcb`, `hardware/DAS_V2.kicad_pro` e `hardware/DAS_V2.kicad_dru`:

| Parâmetro | Especificação V2.1 | Observação |
| :--- | :--- | :--- |
| **Fabricante / Stackup** | **JLCPCB — `JLC04161H-3313`** | Impedância controlada (`Impedance Control: Yes`) |
| **Camadas** | **4 Camadas** (`F.Cu / In1.Cu / In2.Cu / B.Cu`) | `SIG / GND / GND / SIG+PWR` |
| **Dimensões (`Edge.Cuts`)** | **`60,0 × 100,0 mm`** (envelope) | Corpo `60 × 90 mm` + 4 orelhas M3 (raio `5 mm`); furos `H1–H4` (`3,2 mm` NPTH) com centro-a-centro **`50,0 × 90,0 mm`** |
| **Espessura Total** | `1,6 mm` nominal | Cobre `1 oz` (`35 µm`) em todas as 4 camadas |
| **Dielétricos** | Prepreg `3313` (`0,0994 mm`, $\varepsilon_r = 4{,}05$) / Core FR4 (`1,265 mm`, $\varepsilon_r = 4{,}6$) | $\tan\delta = 0{,}02$ |
| **Acabamento Superficial** | **ENIG** (Ouro por imersão) | Obrigatório para planaridade dos LGAs (`0,5 mm`) e `ZED-F9P` |
| **Controle de Impedância** | **RF GNSS `50 Ω`:** `0,18 mm` em `F.Cu` sobre `In1.Cu` (`~49,4 Ω`)<br>**USB FS `~90 Ω`:** `0,20 mm` / gap `0,20 mm` em `F.Cu` | Inclui antipad `SMA_J401_In1_Antipad` em `In1.Cu` sob `J401` |
| **Regras Mínimas / Vias** | Trilha mín. `0,16 mm` / Folga mín. `0,15 mm` / Vias `0,6 mm` ext. × `0,3 mm` furo | 489 vias no total (`336` vias de `GND`), teardrops ativos |
| **Regra Customizada (`.kicad_dru`)** | `SMA_EdgeMount_Clearance`: folga de borda `≥ 0,15 mm` para `J401` | Permite assentamento do SMA de borda `Amphenol 132289` |
| **Estêncil SMD (Recomendado)** | **Pedir estêncil `F.Cu` (Top)** junto com a PCB (`0,10 mm` ou `0,12 mm` espessura, *frameless*) | **Reduz drasticamente** o risco de curtos nos 4 LGAs (`U301–U304`) e nos 54 pads do `ZED-F9P` na montagem manual |

---

## 2. Guia Prático de Montagem 100% Manual (Chapa Aquecedora + Ferro)

A equipe realiza a montagem manualmente com **chapa aquecedora pequena (*hot plate*), ferro de solda, estanho/pasta de solda e multímetro**. Como a DAS V2.1 possui componentes críticos em `F.Cu` e conectores/transceptores em `B.Cu`, **siga rigorosamente a ordem abaixo**:

### Etapa A — Face Superior (`F.Cu`) na Chapa Aquecedora (*Hot Plate*)
1. **Aplicação de pasta de solda:** use **pasta de solda com chumbo (`Sn63/Pb37`, fusão `183 °C`)** — ela funde a temperatura mais baixa que a *lead-free* (`217 °C`), protegendo os sensores MEMS (`ICM-42688-P`, `BMI088`, `MS5611`) e o `ZED-F9P` contra estresse térmico.
   - Se tiver o **estêncil Top**, alinhe com 2–3 PCBs velhas presas com fita Kapton e passe a espátula **uma única vez**.
   - Sem estêncil, aplique quantidade mínima nos pads dos LGAs com seringa fina/palito; excesso de pasta nos LGAs gera curtos invisíveis por baixo do chip.
2. **Atenção especial por componente na `F.Cu`:**
   - **`U401` (`ZED-F9P`, 54 pads + matriz central `Pad 55`):** evite excesso de pasta na grade central de `GND` (cerca de 50% de cobertura é suficiente) para o módulo não "boiar" e desalinhar os pads periféricos.
   - **`U301` (`ICM-42688-P`), `U302` (`BMI088`), `U304` (`IST8310`):** pacotes LGA `0,5 mm`. Confira o ponto de Pino 1 na serigrafia antes de posicionar com pinça antimagnética.
   - **`U303` (`MS5611-01BA`):** **NUNCA toque o furo metálico de pressão** com pinça, pasta, fluxo ou álcool isopropílico e **nunca coloque a placa em lavadora ultrassônica** (destrói o diafragma MEMS).
   - **`J201` (`USB-C`):** os pinos internos ficam sob o corpo metálico; a chapa aquecedora solda muito melhor esses pads do que o ferro. Confira continuidade e ausência de curto entre `VBUS`, `DP`, `DM` e `GND` depois.
   - **`U201` (`STM32G474RET6`, LQFP-64):** se sobrar ponte entre pinos após a chapa, remova facilmente com **bastante fluxo pastoso + malha dessoldadora** e ferro de solda.
3. **Refusão na *hot plate*:** pré-aqueça suavemente até `~150 °C` por `60–90 s`, suba até `~210–220 °C` (para `Sn63/Pb37`) apenas até toda a pasta brilhar e os componentes se auto-alinharem (`20–30 s` acima de `183 °C`), e retire/desligue deixando esfriar sem mexer na placa.
4. **Inspeção intermediária:** antes de virar a placa, inspecione todos os CIs de `F.Cu` com lupa e faça o teste de continuidade de curtos dos trilhos principais (`+5V`, `+3.3V`, `+3.3VA`).

### Etapa B — Face Inferior (`B.Cu`) APENAS com Ferro de Solda
> **⚠️ NÃO coloque a placa novamente na chapa aquecedora de cabeça para baixo** (os componentes pesados de `F.Cu` como `U401` e `L101` podem descolar/cair).

Todos os componentes de `B.Cu` foram escolhidos justamente por serem **100% soldáveis com ferro de solda** (`SOIC-8`, `SOT-23`, `0603/0805 HandSolder`, `JST-PH` e `MicroSD`):
1. Solde primeiro os CIs menores (`U501`, `U502`, `U503`, `D501`, `D502`) e os resistores/capacitores `0603/0805` de `B.Cu`.
2. Solde o slot MicroSD `J501` (`Hirose DM3AT`) alinhando primeiro dois pads de fixação da carcaça.
3. Solde os **9 conectores JST-PH SMD (`J301–J303`, `J402`, `J502–J506`)**: capriche na solda das **abas mecânicas laterais (`MP`)** ao plano `GND` — são elas que suportam o esforço de plugar/desplugar os chicotes sem arrancar as trilhas de sinal.
4. Deixe os *solder jumpers* `JP501–JP504` abertos até definir na integração se a placa será ponta de barramento CAN (ver [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md#43-jumpers-de-terminação-can-bcu)).

### Etapa C — Conectores de Borda e Through-Hole (Por Último)
1. Solde `J401` (`SMA Amphenol 132289`), `J202` (header SWD `1×05`) e `J101` (`XT30PW-M`).
2. Como o XT30 e o SMA ficam ligados a grandes áreas de cobre `GND`, use ponta de ferro mais larga (`350–380 °C`) com fluxo para evitar solda fria.

---

## 3. Recomendações de Integração Mecânica na Aeronave

Como o DAS V2.1 foi projetado para ser reaproveitado em diferentes aeromodelos da equipe (classe Regular e eventual classe Advanced), adote estas práticas na instalação em fuselagem:

- **Fixação e Amortecimento de Vibração:**
  - Os 4 furos M3 (`H1–H4`, `50 × 90 mm`) permitem fixação com **espaçadores/coxins de silicone M3** (*vibration damping grommets* usados em controladoras de voo) ou montagem sobre base rígida desacoplada por **fita dupla-face de espuma acrílica/gel (`3M VHB` ou gel kyosho)**;
  - Evite parafusos de aço carbono muito próximos à borda direita (onde fica o magnetômetro `U304 IST8310`): prefira **parafusos de nylon M3** (ou latão/inox austenítico) e arruelas isolantes.
- **Alinhamento de Eixos:** alinhar a seta **`FWD`** impressa em `F.SilkS` com o nariz da aeronave (conferir a matriz de rotação de cada sensor no firmware antes de fechar o EKF).
- **Proteção do Barômetro (`U303 MS5611`):** cobrir `U303` com um pequeno bloco de **espuma acústica escura de células abertas** (ex.: espuma de microfone) fixada sem vedar o fluxo de ar estático — bloqueia incidência de luz (sensibilidade fotoelétrica do silício) e rajadas diretas de vento dentro da fuselagem.
- **Isolamento Magnético e RF:**
  - Manter cabos de alta corrente (bateria de propulsão / ESC / motor) o mais longe possível da borda direita (`U304 IST8310`), preferencialmente trançados;
  - Posicionar a antena GNSS L1/L2 no topo da fuselagem com visão desobstruída do céu (evitando fibra de carbono acima da antena) e cabo coaxial curto sem dobras fechadas.

---

## 4. Onboarding e Continuidade da Equipe (KiCad 10)

### 4.1 Abrindo o Projeto no KiCad 10
1. Instale o **KiCad 10.0+** (os arquivos usam formato S-expression v10).
2. Clone o repositório e abra **`hardware/DAS_V2.kicad_pro`**.
3. As bibliotecas locais já estão mapeadas via `hardware/fp-lib-table` (`DAS_V2.pretty` contém `LogoAero.kicad_mod`) e `hardware/sym-lib-table`. Todas as demais peças utilizam bibliotecas padrão do KiCad 10.
4. Consulte os MPNs (*Manufacturer Part Numbers*) diretamente nos campos `Manufacturer_Part_Number` e `Manufacturer_Name` dos símbolos/footprints (ou exporte a BOM pelo Eeschema com o preset já salvo em `DAS_V2.kicad_pro`).

### 4.2 Convenções de Repositório e Versionamento
- **Política formal de versões:** siga integralmente o padrão definido em [CHANGELOG.md](CHANGELOG.md) (tags `hw-vX.Y` / `fw-vX.Y.Z` e atualização obrigatória do histórico a cada revisão).
- **Nunca comitar arquivos temporários ou backups do KiCad:** `.gitignore` deve bloquear `*-backups/`, `*.lck`, `*.kicad_prl` locais e relatórios temporários (lição da V1, que tinha arquivos `.lck` commitados).
- **Bibliotecas 100% auto-contidas no repositório:** qualquer símbolo ou footprint fora da biblioteca oficial do KiCad deve estar versionado dentro de `hardware/` (evitando dependências locais quebradas como ocorreu com o `BMP581` na V1).
- **Commits descritivos por domínio:** prefixos claros (`hw:`, `fw:`, `docs:`, `mfg:`), mantendo alterações de esquemático, layout e documentação sincronizadas no mesmo PR/commit.
- **Incremento de revisão:**
  - Alteração apenas em documentação/firmware → não muda revisão do hardware;
  - Alteração elétrica ou de cobre que exija nova PCB → incrementar revisão (`V2.1` → `V2.2`) no *Title Block* das 6 folhas, na serigrafia (`F.SilkS`/`B.SilkS`), em `DAS_V2.kicad_pro`, em `CHANGELOG.md` e na documentação.
- **Nota de evolução mecânica conhecida:** o contorno atual (`60 × 100 mm`) usa 4 orelhas semicirculares para os furos M3; se a equipe decidir simplificar para um retângulo sem orelhas em uma revisão futura (`V2.2`), manter o padrão de entre-furos `50 × 90 mm` se quiser compatibilidade com suportes já impressos em 3D.

### 4.3 Checklist Obrigatório Pré-Gerber (Antes de Pedir Nova Revisão)
Antes de gerar Gerbers/Drill/BOM para fabricação:
- [ ] **KiCad ERC:** `0` erros e `0` avisos injustificados nas 6 folhas (incluindo zero conexões fora do grid e zero bibliotecas externas ausentes).
- [ ] **KiCad DRC:** `0` erros, `0` itens desconectados (`unconnected`) e zonas reconstruídas (`B`).
- [ ] **Paridade Esquemático ↔ PCB:** `Update PCB from Schematic` (`F8`) sem componentes órfãos ou valores divergentes.
- [ ] **Conferência de *Absolute Maximum Ratings* e *Back-Powering*:** revisar nos datasheets cada pino ligado a `5 V` ou `VBAT` (especialmente domínios `3,3 V`, gates de MOSFETs, TVS e `V_USB` do GNSS) e garantir que nenhum pino possa receber tensão enquanto o `VCC` do CI estiver em `0 V`.
- [ ] **Conferência Física de Símbolos, Footprints e Polaridades:** proibir símbolos genéricos de simulação (`Simulation_SPICE:*`); validar **pino a pino** MOSFETs (`G/S/D`), diodos (nunca atribuir footprint de capacitor a diodo), LEDs ativo-baixo (`RTK_STAT`), tântalos, `XT30` e orientação dos LGAs contra o PDF do datasheet.
- [ ] **Conferência de Clock, Pull-ups e Domínios de Energia:** validar cristal HSE + capacitores `C0G` quando houver USB/CAN, somar resistores de pull-up I2C em paralelo (alvo `2,2–4,7 kΩ` total) e conferir que todos os periféricos críticos de voo (incluindo LEDs de status e rádios) operam também quando alimentados apenas pela bateria (pós-ORing).
- [ ] **Conferência de Impedância, Stackup e Acabamento:** validar larguras `50 Ω` / `90 Ω` na calculadora do fabricante escolhido (`JLC04161H-3313` ou equivalente) e especificar explicitamente o acabamento **ENIG** no pedido.
- [ ] **Serigrafia Legível:** todos os conectores com designador, função e legenda de pino 1 visíveis após soldagem (altura ≥ `0,8 mm`, sem texto cortado pela borda nem sobre pads/vias abertas).
- [ ] **Atualização dos Docs e Versionamento:** refletir qualquer alteração de pino/componente em [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md), registrar a nova revisão em [CHANGELOG.md](CHANGELOG.md) e regenerar os renders 3D em `docs/images/`.
