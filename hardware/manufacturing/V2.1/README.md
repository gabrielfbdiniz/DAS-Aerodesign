# Pacote de Fabricação e Compras — DAS V2.1 (JLCPCB + Mouser)

Arquivos exportados do KiCad 10 para fabricação da PCB na **JLCPCB** e compra de componentes na **Mouser Electronics**, revisados com `ERC = 0` e `DRC = 0`.

---

## 1. Arquivos deste Diretório

| Arquivo / Pasta | Finalidade |
| :--- | :--- |
| `DAS_V2.1_Gerbers_JLCPCB.zip` | Pacote único para upload na JLCPCB: 11 camadas Gerber (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, `F/B.Mask`, `F/B.SilkS`, `F/B.Paste`, `Edge.Cuts`), furação Excellon (`PTH.drl` e `NPTH.drl`) e `.gbrjob`. |
| `gerbers/` | Gerbers individuais, arquivos `.drl` e mapas de furação (`PTH/NPTH-drl_map.pdf`). |
| `DAS_V2.1_BOM_Mouser_Import.csv` | Planilha pronta para importação no Mouser BOM Tool: `63` linhas de componentes da placa (MPNs compatíveis com catálogo Mouser) + `3` linhas opcionais de alojamentos/terminais JST-PH para chicotes (`66` linhas no total). |
| `DAS_V2.1_BOM_Completa.csv` | BOM bruta exportada pelo KiCad 10 (`170` instâncias, incluindo furos `H1–H4` e jumpers `JP501–JP504`). |
| `DAS_V2.1_POS_All.csv` | Coordenadas X/Y, rotação e face (`top`/`bottom`) de todos os componentes. |

---

## 2. Parâmetros do Pedido na JLCPCB

Ao carregar `DAS_V2.1_Gerbers_JLCPCB.zip` em `jlcpcb.com`, configurar:

| Campo | Valor | Motivo |
| :--- | :--- | :--- |
| **Base Material / Layers** | `FR-4` / `4` camadas | `F.Cu / In1.Cu (GND) / In2.Cu (GND) / B.Cu` |
| **Dimensions** | `60 × 100 mm` *(auto-detectado)* | Conferir no *Gerber Viewer* |
| **Thickness / Stackup** | `1.6 mm` / **`JLC04161H-3313`** | Prepreg `3313` (`0,0994 mm`, $\varepsilon_r = 4{,}05$) |
| **Impedance Control** | **`Yes`** | Microstrip RF `50 Ω` (`0,18 mm`) |
| **Copper Weight** | `1 oz` externo / `1 oz` interno | `35 µm` configurado no KiCad |
| **Surface Finish** | **`ENIG-RoHS`** | Planaridade para LGAs `0,5 mm` (`U301–U304`) e `ZED-F9P` |
| **Stencil** | **`Yes` — Top Side Only (`F.Cu`), `Frameless`, `0.10` ou `0.12 mm`** | Recomendado para montagem manual na *hot plate* |
| **Mark on PCB** | *Specify a location* ou *Remove Order Number* | Evita código de lote sobre legendas de `B.SilkS` |

---

## 3. Pedido na Mouser (`DAS_V2.1_BOM_Mouser_Import.csv`)

### Importação no Mouser BOM Tool (`mouser.com/Bom/`)
Mapear as colunas:
- `Manufacturer Part Number` → **Part Number**
- `Quantity_Buy_1_Board` (ou `Quantity_Buy_2_Boards` para montar 2 placas com folga de passivos) → **Quantity**
- `Customer Reference` → **Customer Reference**

### Substituições *Drop-in* Aplicadas para o Catálogo Mouser

Todos os substitutos abaixo têm pinagem e footprint verificados contra a PCB V2.1:

| Ref | MPN no Esquemático | MPN Mouser (*Drop-in*) | Observação Técnica |
| :---: | :--- | :--- | :--- |
| `Y201` | `X322516MLB4SI` (Yangxing) | `ECS-160-12-33-AGN-TR` (ECS) | `16 MHz`, `12 pF`, `3225` 4-pad, ±25 ppm |
| `L101` | `SWPA6045S100MT` (Sunlord) | `SRN6045-100M` (Bourns) | `10 µH`, `6045` blindado, mesmo pad `L_APV_APH0630` |
| `D101` | `SS34` (MDD, `D_SMA`) | `B340A-13-F` (Diodes Inc.) | `3 A / 40 V` Schottky em `SMA` (`DO-214AC`). **Não** substituir por Vishay `SS34-E3` (`SMC`, não cabe no footprint). |
| `D104` | `SS14` (MDD, `D_SMA`) | `SS14-E3/61T` (Vishay) | `1 A / 40 V` Schottky em `SMA` (`DO-214AC`) |
| `Q101` | `AO3401A` (`SOT-23`) | `DMP3098L-7` (Diodes Inc.) | P-MOSFET `-30 V / -3,8 A`, `SOT-23` (`1:G, 2:S, 3:D`) |
| `Q201` | `AO3400A` (`SOT-23`) | `DMN2075U-7` (Diodes Inc.) | N-MOSFET `20 V / 4,2 A`, `SOT-23` (`1:G, 2:S, 3:D`), *logic-level* `3,3 V` |
| `D203` | `SK6812MINI` (OPSCO) | `2686` (Adafruit / Mouser `485-2686`) | Pack com 10× `SK6812MINI` `3535` (pedir `Qty = 1` pack). **Não** trocar por Inolux `IN-PI33TBTPRPGPB` (pinagem incompatível). |
| `J202` | `PinHeader_1x05_P2.54mm` | `61300511121` (Würth Elektronik) | Header `1×05` `2,54 mm` vertical |
| `J301–J506` | `S4B-PH-SM4-TB` / `S6B-PH-SM4-TB` | `S4B-PH-SM4-TB(LF)(SN)` / `S6B-PH-SM4-TB(LF)(SN)` | Código completo JST na Mouser (`8×` 4P + `1×` 6P) |

### Itens Fora do Catálogo Mouser (Comprar à Parte)

A Mouser não distribui iSentek nem AMASS; estes dois componentes foram omitidos do CSV da Mouser para evitar erro na importação:

| Ref | Componente | Qty/Placa | Fornecimento / Alternativa |
| :---: | :--- | :---: | :--- |
| `U304` | `IST8310` (iSentek, LGA-16 `3×3 mm`) | `1` | LCSC / fornecedores asiáticos (ou retirar de módulo breakout). A placa opera normalmente sem `U304` e aceita magnetômetro externo em `J301` (`I2C2`). |
| `J101` | `XT30PW-M` (AMASS, horizontal PCB) | `1` | Lojas de aeromodelismo / Mercado Livre / LCSC. |

*Nota mecânica:* prever também 4 parafusos M3 de nylon e coxins/porcas M3 para montagem sem perturbação magnética próxima a `U304`.
