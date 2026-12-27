# Pacote de Fabricação e Pedido — DAS V2.1 (JLCPCB + BOM Mouser)

Este diretório reúne os arquivos prontos para fabricação da PCB (**JLCPCB**) e compra de componentes (**Mouser Electronics**) da revisão **DAS V2.1**, gerados diretamente dos arquivos KiCad 10 após validação limpa (**`ERC = 0 erros / 0 avisos`** e **`DRC = 0 violações / 0 desconectados`**).

---

## 1. Conteúdo do Pacote

| Arquivo / Pasta | Para que Serve |
| :--- | :--- |
| **`DAS_V2.1_Gerbers_JLCPCB.zip`** | **Arquivo único para upload na JLCPCB** — contém todas as 11 camadas Gerber (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, `F/B.Mask`, `F/B.SilkS`, `F/B.Paste`, `Edge.Cuts`) + furação Excellon separada (`PTH.drl` e `NPTH.drl`) + `.gbrjob`. |
| `gerbers/` | Arquivos Gerber individuais, furação `.drl` e mapas de furação (`PTH/NPTH-drl_map.pdf`). |
| **`DAS_V2.1_BOM_Mouser_Import.csv`** | **Planilha pronta para o Mouser BOM Tool** (`64` linhas de componentes da placa com MPNs verificados no catálogo da Mouser + `3` linhas opcionais de alojamentos/terminais JST-PH para crimpar chicotes). |
| **`DAS_V2.1_BOM_Completa.csv`** | BOM bruta exportada pelo KiCad 10 (referência de engenharia). |
| **`DAS_V2.1_POS_All.csv`** | Coordenadas X/Y, rotação e face (`F.Cu`/`B.Cu`) de todos os componentes (guia de montagem manual ou futuro PCBA). |

---

## 2. Configuração Exata do Pedido na JLCPCB (PCB + Estêncil)

Ao subir **`DAS_V2.1_Gerbers_JLCPCB.zip`** em [jlcpcb.com](https://jlcpcb.com), selecione **exatamente**:

| Campo na JLCPCB | Valor Obrigatório | Motivo |
| :--- | :--- | :--- |
| **Base Material / Layers** | **`FR-4` / `4` camadas** | `F.Cu / In1.Cu (GND) / In2.Cu (GND) / B.Cu` |
| **Dimensions** | `60 × 100 mm` *(auto-detectado)* | Conferir no *Gerber Viewer* da JLCPCB |
| **PCB Thickness / Stackup** | **`1.6 mm` / `JLC04161H-3313`** | Prepreg `3313` (`0,0994 mm`, $\varepsilon_r = 4{,}05$) |
| **Impedance Control** | **`Yes`** | Controla a microstrip RF `50 Ω` (`0,18 mm`) |
| **Copper Weight** | **`1 oz` externo / `1 oz` interno** | `35 µm` no stackup do KiCad |
| **Surface Finish** | **`ENIG-RoHS`** | Obrigatório para planaridade dos LGAs `0,5 mm` (`U301–U304`) e `ZED-F9P` |
| **Order Together → Stencil** | **`Yes` — Top Side Only (`F.Cu`), `Frameless`, `0.10` ou `0.12 mm`** | Altamente recomendado para soldagem manual dos LGAs e `ZED-F9P` na chapa aquecedora |
| **Mark on PCB** | *Specify a location* ou *Remove Order Number* | Evita código da JLCPCB em cima das legendas de `B.SilkS` |

---

## 3. Pedido na Mouser (`DAS_V2.1_BOM_Mouser_Import.csv`)

### Como importar na Mouser:
1. Acesse **Mouser BOM Tool** (`mouser.com/Bom/`);
2. Faça upload de **`DAS_V2.1_BOM_Mouser_Import.csv`**;
3. Mapeie:
   - `Manufacturer Part Number` → **Part Number**
   - `Quantity_Buy_1_Board` (ou `Quantity_Buy_2_Boards` se for montar 2 placas com reserva) → **Quantity**
   - `Customer Reference` → **Customer Part Number / Reference**

### Substituições *Drop-in* Aplicadas para 100% Compatibilidade Mouser
Todos os itens abaixo foram verificados pino a pino e footprint por footprint contra a PCB V2.1:

| Ref | MPN no Esquemático | MPN Mouser (Drop-in) | Motivo Técnico |
| :---: | :--- | :--- | :--- |
| `Y201` | `X322516MLB4SI` (Yangxing) | **`ECS-160-12-33-AGN-TR`** (ECS) | `16 MHz`, `12 pF`, `3225` 4-pad, ±25 ppm (Yangxing é LCSC-only) |
| `L101` | `SWPA6045S100MT` (Sunlord) | **`SRN6045-100M`** (Bourns) | `10 µH`, `6045` blindado, mesmo pad `L_APV_APH0630` |
| `D101` | `SS34` (MDD, `D_SMA`) | **`B340A-13-F`** (Diodes Inc.) | `3 A / 40 V` Schottky em **`SMA` (`DO-214AC`)** — *NÃO usar Vishay `SS34-E3`, que é `SMC` e não cabe!* |
| `D104` | `SS14` (MDD, `D_SMA`) | **`SS14-E3/61T`** (Vishay) | `1 A / 40 V` Schottky em `SMA` (`DO-214AC`) |
| `Q101` | `AO3401A` (SOT-23) | **`DMP3098L-7`** (Diodes Inc.) | P-MOSFET `-30 V / -3,8 A`, SOT-23 (`1:G, 2:S, 3:D`), ainda mais robusto para LiPo 4S |
| `Q201` | `AO3400A` (SOT-23) | **`DMN2075U-7`** (Diodes Inc.) | N-MOSFET `20 V / 4,2 A`, SOT-23 (`1:G, 2:S, 3:D`), *logic-level* `3,3 V` |
| `D203` | `SK6812MINI` (OPSCO) | **`2686`** (Adafruit / Mouser `485-2686`) | **Pack com 10× `SK6812MINI` 3535 genuínos** (pedir `Qty = 1` pack). *Não substituir por Inolux `IN-PI33TBTPRPGPB` (pinagem diferente!)* |
| `J202` | `PinHeader_1x05_P2.54mm` | **`61300511121`** (Würth Elektronik) | Barra de pinos `1×05` `2,54 mm` vertical ouro |
| `J301–J506` | `S4B-PH-SM4-TB` / `S6B-PH-SM4-TB` | **`S4B-PH-SM4-TB(LF)(SN)`** / **`S6B-PH-SM4-TB(LF)(SN)`** | Código completo JST no catálogo Mouser (`8×` 4 vias + `1×` 6 vias) |

### ⚠️ Únicos 2 Componentes NÃO Vendidos pela Mouser (Comprar à Parte)
A Mouser **não distribui** iSentek nem AMASS. Estes 2 itens não estão no CSV da Mouser para evitar erro no import:

| Ref | Componente | Qty/Placa | Onde Comprar / Alternativa |
| :---: | :--- | :---: | :--- |
| **`U304`** | **`IST8310`** (iSentek, LGA-16 `3×3 mm`) | `1` | LCSC / AliExpress / fornecedor asiático (ou reaproveitar chip de um módulo breakout `IST8310`). **A placa opera normalmente sem `U304` montado** (e aceita magnetômetro externo em `J301 I2C2` caso prefiram). |
| **`J101`** | **`XT30PW-M`** (AMASS, horizontal PCB) | `1` | Mercado Livre / lojas de aeromodelismo no Brasil / LCSC. |

*(Lembrete mecânico: adquirir também **4× parafusos M3 de nylon + porcas/coxins de silicone M3** para fixação da placa sem interferência magnética.)*
