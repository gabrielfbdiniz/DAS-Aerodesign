# Fabricação, Montagem Manual e Guia de Projeto (KiCad 10) — DAS V2.1

Parâmetros de fabricação da PCB na JLCPCB, sequência de montagem manual (*hot plate* + ferro de solda), cuidados de instalação na aeronave e checklist pré-Gerber para futuras revisões.

O pacote fechado de fabricação (Gerbers ZIP, Drill, BOM completa, BOM Mouser e POS) está em [hardware/manufacturing/V2.1/README.md](../hardware/manufacturing/V2.1/README.md).

---

## 1. Parâmetros de Fabricação da PCB (JLCPCB)

Valores alinhados a `hardware/DAS_V2.kicad_pcb`, `hardware/DAS_V2.kicad_pro` e `hardware/DAS_V2.kicad_dru`:

| Parâmetro | Valor V2.1 | Observação |
| :--- | :--- | :--- |
| **Stackup** | **JLCPCB `JLC04161H-3313`** (`1,6 mm`, `4` camadas) | `F.Cu / In1.Cu (GND) / In2.Cu (GND) / B.Cu`, `Impedance Control: Yes` |
| **Dimensões (`Edge.Cuts`)** | `60,0 × 100,0 mm` (envelope) | Corpo `60 × 90 mm` + 4 orelhas M3 (raio `5 mm`); furos `H1–H4` (`3,2 mm` NPTH) em `50,0 × 90,0 mm` |
| **Cobre / Dielétricos** | `1 oz` (`35 µm`) nas 4 camadas | Prepreg `3313` (`0,0994 mm`, $\varepsilon_r = 4{,}05$), Core FR4 (`1,265 mm`, $\varepsilon_r = 4{,}6$), $\tan\delta = 0{,}02$ |
| **Acabamento** | **ENIG-RoHS** | Necessário para planaridade dos LGAs (`0,5 mm`) e dos 54 pads do `ZED-F9P` |
| **Impedância** | RF `50 Ω`: `0,18 mm` em `F.Cu` (`~49–50 Ω`)<br>USB FS: `0,20 mm` / gap `0,20 mm` em `F.Cu` | Antipad `SMA_J401_In1_Antipad` em `In1.Cu` sob `J401` |
| **Regras / Vias** | Trilha mín. `0,16 mm` / folga `0,15 mm` / vias `0,6 mm` × `0,3 mm` | `489` vias (`336` de `GND`), *teardrops* ativos |
| **Regra `.kicad_dru`** | `SMA_EdgeMount_Clearance`: folga de borda `≥ 0,15 mm` para `J401` | Permite assentamento do `Amphenol 132289` |
| **Estêncil SMD** | **`F.Cu` (Top) apenas**, *frameless*, `0,10` ou `0,12 mm` | Fortemente recomendado para reduzir curtos nos LGAs (`U301–U304`) e `U401` |

---

## 2. Sequência de Montagem Manual (*Hot Plate* + Ferro)

A montagem é feita manualmente com chapa aquecedora (*hot plate*), ferro de solda, pasta de solda e multímetro. Como `F.Cu` concentra os CIs LGA/QFP e `B.Cu` concentra conectores e transceptores, a ordem abaixo deve ser respeitada.

### Etapa A — Face Superior (`F.Cu`) na *Hot Plate*
1. **Pasta de solda:** usar pasta com chumbo (`Sn63/Pb37`, fusão `183 °C`). A temperatura mais baixa em relação à liga *lead-free* (`217 °C`) reduz o estresse térmico sobre os sensores MEMS (`U301–U303`) e o `ZED-F9P`.
   - Com estêncil Top, travar a placa com 2–3 PCBs de apoio e fita Kapton e aplicar a pasta em uma única passada.
   - Sem estêncil, dosar o mínimo necessário nos LGAs; excesso de pasta gera curtos ocultos sob o encapsulamento.
2. **Cuidados por componente em `F.Cu`:**
   - **`U401` (`ZED-F9P`, 54 pads + matriz central `Pad 55`):** cobrir cerca de 50% da matriz central de `GND` para evitar que o módulo flutue sobre excesso de solda e desalinhe os pads periféricos.
   - **`U301` (`ICM-42688-P`), `U302` (`BMI088`), `U304` (`IST8310`):** LGAs de `0,5 mm`; conferir marcação de Pino 1 antes de assentar com pinça antimagnética.
   - **`U303` (`MS5611-01BA`):** não encostar pinça, pasta, fluxo ou álcool isopropílico no furo metálico de pressão, e **nunca usar lavadora ultrassônica** (danifica o diafragma MEMS).
   - **`J201` (`USB-C`):** os pads traseiros ficam sob a carcaça metálica e soldam muito melhor na *hot plate* do que no ferro. Conferir ausência de curto entre `VBUS`, `DP`, `DM` e `GND` após o resfriamento.
   - **`U201` (`STM32G474RET6`, `LQFP-64`):** eventuais pontes entre pinos após a refusão saem facilmente com fluxo pastoso, malha dessoldadora e ferro.
3. **Perfil na *hot plate*:** pré-aquecer até `~150 °C` por `60–90 s`, elevar até `210–220 °C` (`Sn63/Pb37`) por `20–30 s` acima de `183 °C` até os componentes se alinharem, desligar e aguardar resfriamento sem movimentar a placa.
4. **Checagem intermediária:** inspecionar visualmente com lupa e medir resistência para `GND` em `+5V`, `+3.3V` e `+3.3VA` antes de iniciar `B.Cu`.

### Etapa B — Face Inferior (`B.Cu`) Apenas com Ferro de Solda

> [!WARNING]
> Não recoloque a placa invertida na *hot plate*: componentes mais pesados de `F.Cu` (`U401`, `L101`, `C102`) podem se deslocar ou cair.

Todos os componentes de `B.Cu` (`SOIC-8`, `SOT-23`, `0603/0805 HandSolder`, JST-PH e MicroSD) são soldáveis com ferro:
1. Soldar primeiro os CIs (`U501`, `U502`, `U503`, `D501`, `D502`) e os passivos `0603`/`0805`.
2. Soldar `J501` (`Hirose DM3AT-SF-PEJM5`) fixando primeiro dois pads da blindagem metálica.
3. Soldar os 9 conectores JST-PH (`J301–J303`, `J402`, `J502–J506`), preenchendo bem as abas mecânicas laterais (`MP`) ao `GND` para resistir à força de plugar/desplugar os chicotes.
4. Manter `JP501–JP504` abertos até definir a topologia de terminação CAN na aeronave (ver [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md#43-jumpers-de-terminação-can-bcu)).

### Etapa C — Conectores de Borda e Through-Hole (Por Último)
1. Soldar `J401` (`SMA Amphenol 132289`), `J202` (header SWD `1×05`) e `J101` (`XT30PW-M`).
2. Por estarem ligados a grandes áreas de cobre de `GND`, usar ponta larga (`350–380 °C`) com fluxo para evitar solda fria, controlando o tempo de contato térmico nos pinos TH de `J101` (`XT30`) devido à proximidade com `C508`, `C509`, `JP504` e `J504` na face inferior (`B.Cu`).

---

## 3. Integração Mecânica na Aeronave

- **Fixação e amortecimento:** montar pelos 4 furos M3 (`H1–H4`, `50 × 90 mm`) com coxins de silicone M3 ou base rígida desacoplada por espuma acrílica/gel (`3M VHB` ou equivalente). Usar **parafusos de nylon M3** (ou latão/inox austenítico) para evitar perturbação magnética próxima a `U304` (`IST8310`, borda direita).
- **Orientação:** alinhar a seta `FWD` impressa em `F.SilkS` ao eixo longitudinal (nariz) da aeronave e confirmar a matriz de rotação de cada sensor no firmware antes de fechar a fusão de sensores.
- **Barômetro (`U303 MS5611`):** cobrir o sensor com espuma acústica escura de células abertas, sem vedar a tomada estática, para bloquear incidência de luz e rajadas diretas dentro da fuselagem.
- **EMI magnética e RF:** manter cabos de alta corrente (bateria de propulsão / ESC / motor) trançados e afastados da borda direita (`U304`). Montar a antena GNSS L1/L2 no topo da fuselagem, com céu aberto e sem fibra de carbono acima do elemento radiante.

---

## 4. Trabalho no KiCad 10 e Checklist Pré-Gerber

### 4.1 Abertura do Projeto
1. Usar **KiCad 10.0+** e abrir `hardware/DAS_V2.kicad_pro`.
2. Bibliotecas locais estão mapeadas em `hardware/fp-lib-table` (`DAS_V2.pretty/LogoAero.kicad_mod`) e `hardware/sym-lib-table`; os demais componentes usam bibliotecas padrão do KiCad 10.
3. MPNs estão nos campos `Manufacturer_Part_Number` / `Manufacturer_Name` dos símbolos.

### 4.2 Convenções de Repositório
- Não commitar arquivos temporários ou de lock (`*-backups/`, `*.lck`, `*.kicad_prl` locais).
- Toda biblioteca customizada (símbolo ou footprint fora da biblioteca oficial) deve ficar versionada dentro de `hardware/`.
- Usar prefixos objetivos nos commits (`hw:`, `fw:`, `sw:`, `docs:`, `mfg:`).
- Qualquer alteração elétrica ou de cobre exige incremento de revisão (`V2.1` → `V2.2`) nos *Title Blocks* das 6 folhas e de `DAS_V2.kicad_pcb`, na serigrafia, em [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md) e em [CHANGELOG.md](CHANGELOG.md).

### 4.3 Checklist Pré-Gerber
Antes de exportar Gerbers/BOM de qualquer nova revisão:
- [ ] **ERC:** `0` erros e `0` avisos injustificados nas 6 folhas (sem conexões fora do grid nem bibliotecas externas ausentes).
- [ ] **DRC:** `0` violações, `0` redes desconectadas e zonas preenchidas (`B`).
- [ ] **Paridade Esquemático ↔ PCB:** `Update PCB from Schematic` (`F8`) sem divergências.
- [ ] **Limites absolutos e *back-powering*:** conferir nos datasheets todo pino exposto a `5 V` ou `VBAT` (domínios `3,3 V`, gates de MOSFETs, TVS, `V_USB` do GNSS) e garantir que nenhum pino seja energizado com o `VCC` do CI em `0 V`.
- [ ] **Símbolos, footprints e polaridades:** zero símbolos `Simulation_SPICE:*`; conferir pino a pino MOSFETs (`G/S/D`), diodos, LEDs ativo-baixo (`RTK_STAT`), capacitor polarizado `C102`, `XT30` e orientação dos LGAs contra os datasheets.
- [ ] **Clock, pull-ups e alimentação:** conferir cristal HSE + capacitores `C0G`, pull-up equivalente de cada I2C (`2,2–4,7 kΩ`) e alimentação pós-ORing de cargas críticas de voo.
- [ ] **Stackup, impedância e acabamento:** validar larguras `50 Ω` / `90 Ω` no stackup escolhido (`JLC04161H-3313`) e especificar **ENIG**.
- [ ] **Serigrafia e *Title Blocks*:** legendas `≥ 0,8 mm`, sem corte na borda nem sobre pads/vias abertas; revisão atualizada tanto nos `.kicad_sch` quanto em `DAS_V2.kicad_pcb`.
- [ ] **Documentação sincronizada:** atualizar [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md), [CHANGELOG.md](CHANGELOG.md), pacote em `hardware/manufacturing/` e renders/PDFs em `docs/`.
