# Procedimento de Bancada (*Bring-up*), Validação e Errata — DAS V2.1

**Status Atual da Revisão V2.1:** 🟡 **Esquemático e Layout 4L concluídos — Fabricação e *Bring-up* físico pendentes.**

Este guia define a sequência segura para energizar e validar uma placa **DAS V2.1** recém-montada, dividido em dois níveis para refletir os instrumentos disponíveis na equipe:
- **Nível 1 (Bancada Básica da Equipe):** executável 100% com **multímetro, cabo USB-C, ST-Link e notebook**;
- **Nível 2 (Validação Estendida — Lab de Eletrônica do ITA):** medições opcionais recomendadas quando houver acesso a **fonte de bancada com limite de corrente** e **osciloscópio**.

> **Referência de pinos, LEDs e conectores:** Consulte [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md).

---

## Evidências Fotográficas da Placa Montada (Preencher Após Montagem)

<!-- TODO [IMAGEM]: Inserir foto em alta resolução da face superior (F.Cu) da DAS V2.1 montada em docs/validation/v2_1_board_top.jpg -->
<!-- TODO [IMAGEM]: Inserir foto em alta resolução da face inferior (B.Cu) da DAS V2.1 montada em docs/validation/v2_1_board_bottom.jpg -->

| Face | Arquivo Sugerido | O que Registrar |
| :---: | :--- | :--- |
| **Superior (`F.Cu`)** | `docs/validation/v2_1_board_top.jpg` | Qualidade da solda de `U201` (LQFP-64), `U301–U304` (LGAs), `U401` (`ZED-F9P`), `U101` (Buck) e `J201` (USB-C) |
| **Inferior (`B.Cu`)** | `docs/validation/v2_1_board_bottom.jpg` | Alinhamento dos 9 JST-PH SMD (`J301–J506`), abas mecânicas `MP`, `J501` MicroSD e jumpers `JP501–JP504` |

---

## Fase 1 — Inspeção Visual e Teste de Curtos (SEM Energia — Multímetro)

**Nunca energize a placa antes de concluir 100% desta etapa.**

### 1.1 Inspeção Visual (Lupa / Celular em Macro)
- [ ] Orientação do Pino 1 confirmada em: `U101`, `U102`, `U103`, `U201`, `U202`, `U301`, `U302`, `U303`, `U304`, `U401`, `U501`, `U502`, `U503`.
- [ ] Polaridade confirmada em: `C102` (tântalo `47 µF` — barra = `+` em `VBAT_PROT`), `D101`, `D102`, `D103`, `D104`, `D201–D205`, `D401–D403`, `D501`, `D502`.
- [ ] Conector `J101` (`XT30`): confirmar que o terminal chanfrado (`-`, Pad 1) está no `GND` e o terminal plano (`+`, Pad 2) está em `VBAT_RAW`.
- [ ] Sem pontes de solda entre pinos adjacentes em `U201` (LQFP-64), `J201` (USB-C) e `U202`/`U503` (SOT-23-6).
- [ ] Resíduos de fluxo limpos (com cuidado para **não** deixar álcool/fluxo entrar no furo de pressão do barômetro `U303 MS5611`).

### 1.2 Medição de Resistência para `GND` (Multímetro em Ohms / Diodo)

Com a placa **desenergizada** e sem nenhum periférico/cartão SD plugado, meça a resistência (ponta preta no `GND`, ponta vermelha no trilho). Leituras próximas a `0–10 Ω` indicam **curto-circuito — NÃO ENERGIZE**.

| Trilho | Ponto de Medição Seguro | Critério Esperado (Sem Curto) | Medido (`Ω`) | Status |
| :--- | :--- | :--- | :---: | :---: |
| **`VBAT_RAW`** | `J101` Pad 2 (`+`) | `> 10 kΩ` (carregando capacitores) | `___` | `[ ]` |
| **`VBAT_PROT`** | Terminal `+` de `C102` | `> 10 kΩ` | `___` | `[ ]` |
| **`+5V_BUCK`** | Lado saída de `L101` / cátodo `C105` | `> 5 kΩ` | `___` | `[ ]` |
| **`+5V`** | Cátodo de `D101` / `D104` ou `C109` | `> 1 kΩ` | `___` | `[ ]` |
| **`+5V_EXT`** | `J505` Pino 1 | `> 1 kΩ` (e continuidade `< 1 Ω` até `+5V` via `F101`) | `___` | `[ ]` |
| **`+3.3V`** | `J202` Pino 1 (`SWD 3V`) | `> 500 Ω` (típ. alguns `kΩ`) | `___` | `[ ]` |
| **`+3V3_EXT`** | `J301` Pino 1 | `> 500 Ω` (e continuidade `< 2 Ω` até `+3.3V` via `F102`) | `___` | `[ ]` |
| **`+3.3VA`** | `C113` / `C301` lado `+` | `> 1 kΩ` | `___` | `[ ]` |
| **`VDDA`** | `C210` / `C211` lado `+` | `> 1 kΩ` (e `< 2 Ω` até `+3.3VA` via `FB201`) | `___` | `[ ]` |
| **`VBUS`** | `C212` / `D104` ânodo | `> 10 kΩ` | `___` | `[ ]` |

---

## Fase 2 — Energização Segura e Validação dos Trilhos DC

### 2.1 Primeiro Power-On Seguro (Bancada Básica — Via USB-C)
> **⚠️ Regra de Segurança sem Fonte de Bancada:** Nunca faça a primeira energização conectando direto uma bateria LiPo (uma LiPo entrega dezenas de ampères em milissegundos e vaporiza trilhas se houver curto oculto).
> - Faça a **primeira energização via cabo USB-C (`J201`)** ligado a um *hub* USB alimentado ou porta USB de PC (corrente naturalmente limitada a `500 mA`).
> - Mantenha o dedo próximo (sem pressionar) a `U102`, `U103`, `U201` e `U401` nos primeiros 5 segundos: se qualquer componente aquecer instantaneamente, desconecte na hora.
> - **Sinal de vida esperado:** LED verde `D201` (`PWR_GRN`) acende imediatamente.

### 2.2 Validação do Buck (`U101`) com Bateria / Fonte Externa
- **Com fonte de bancada (ideal — Lab ITA):** ajuste para **`12,0 V`** e limite de corrente em **`150–200 mA`** antes de conectar em `J101`. Com a placa vazia (sem periféricos externos), o consumo em repouso deve ficar abaixo de **`~120–180 mA`**.
- **Sem fonte de bancada (apenas multímetro + LiPo 2S/3S):** só conecte a bateria em `J101` **após** a placa já ter ligado e passado em todas as medições via USB-C **e** após confirmar ausência de curto em `VBAT_RAW`, `VBAT_PROT` e `+5V_BUCK`. Como precaução extra na 1ª ligação com LiPo, insira temporariamente um resistor de `10 Ω / 2 W` (ou fusível automotivo/vidro de `500 mA`) em série com o fio positivo do cabo de teste.

### 2.3 Tabela de Tensões DC — Esperado vs. Medido

| Trilho | Ponto de Medição | Esperado (Só USB-C) | Medido (USB-C) | Esperado (LiPo 3S `~11,1–12,6 V`) | Medido (LiPo) | Status |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **`VBAT_RAW`** | `J101` Pad 2 (`+`) | `0 V` | `___ V` | `11,1 – 12,6 V` | `___ V` | `[ ]` |
| **`VBAT_PROT`** | `C102` (`+`) | `0 V` | `___ V` | `VBAT_RAW − < 0,05 V` | `___ V` | `[ ]` |
| **`+5V_BUCK`** | Saída `L101` / `C105` | `0 V` *(bloqueado por `D101`)* | `___ V` | **`5,22 – 5,36 V`** *(nom. `5,29 V`)* | `___ V` | `[ ]` |
| **`+5V`** | Cátodo `D101` / `C109` | **`4,50 – 4,75 V`** | `___ V` | **`4,85 – 5,10 V`** | `___ V` | `[ ]` |
| **`+5V_EXT`** | `J505` Pino 1 | `= +5V` | `___ V` | `= +5V` | `___ V` | `[ ]` |
| **`+3.3V`** | `J202` Pino 1 | **`3,23 – 3,37 V`** | `___ V` | **`3,23 – 3,37 V`** | `___ V` | `[ ]` |
| **`+3V3_EXT`** | `J301` Pino 1 | `= +3.3V` | `___ V` | `= +3.3V` | `___ V` | `[ ]` |
| **`+3.3VA`** | `C113` (`+`) | **`3,23 – 3,37 V`** | `___ V` | **`3,23 – 3,37 V`** | `___ V` | `[ ]` |
| **`VDDA`** | `C210` (`+`) | `= +3.3VA` | `___ V` | `= +3.3VA` | `___ V` | `[ ]` |
| **OR-ing (USB+Bat)** | `C212` (`VBUS`) com LiPo + USB desconectado | — | — | **`0,00 V`** *(sem back-feeding via `D104`)* | `___ V` | `[ ]` |

---

## Fase 3 — Gravação SWD, Clock HSE e Testes Modulares por Subsistema

> **Estratégia recomendada para a equipe (Testes Isolados):** Criar **um firmware mínimo de teste por subsistema** (ex.: `01_blink_usb`, `02_imu_spi`, `03_baro_mag`, `04_gnss_bridge`, `05_sd_spi`, `06_can_loopback`, `07_rc_telem_ui`) é uma excelente prática de engenharia. Ela isola falhas de soldagem de bugs de software e permite validar a placa inteira usando apenas o ST-Link e um terminal serial no notebook (mesmo sem osciloscópio!).

### 3.1 Conexão ST-Link e Validação do Cristal HSE (`Y201 16 MHz`)
1. Conecte o ST-Link em `J202` (`1:3.3V / 2:SWDIO / 3:SWCLK / 4:GND / 5:NRST`) com a placa alimentada via USB-C.
2. Abra o **STM32CubeProgrammer** e verifique se o chip `STM32G474RE` (512 KB Flash) é detectado via SWD.
3. **Teste indireto do cristal HSE sem osciloscópio:** grave o firmware mínimo `01_blink_usb` configurado com **HSE `16 MHz` → PLL `170 MHz`** (sem fallback para HSI) + **USB-CDC** + piscar `D202` (`PC13`) a `1 Hz`.
   - Se `HAL_RCC_OscConfig()` retornar `HAL_OK`, `D202` piscar exatamente a `1 Hz` e o PC enumerar a porta COM virtual USB-CDC sem erros por `> 10 minutos`, o cristal `Y201` (`16 MHz`), `C201`/`C202` (`15 pF`) e a interface USB (`J201` + `U202`) estão eletricamente validados!
4. Teste também o bootloader ROM USB DFU: segure `SW201` (`BOOT0`), pressione e solte `SW202` (`RESET`), solte `SW201` → o PC deve detectar `STM32 BOOTLOADER` no USB.

### 3.2 Matriz de Validação Funcional por Subsistema

| Teste | Firmware Sugerido | Procedimento de Bancada | Critério de Aprovação (Esperado) | Resultado Medido | Status |
| :---: | :--- | :--- | :--- | :--- | :---: |
| **T1** | `01_clock_usb_ui` | HSE `16 MHz` → `170 MHz`, USB-CDC, `D202` (`PC13`), `D203` (`SK6812MINI`), `BZ201` (`PA1` PWM `2,7 kHz`) | Porta COM enumera e permanece estável `> 10 min`; LED azul pisca a `1 Hz`; RGB alterna R/G/B; buzzer emite tom limpo | `___` | `[ ]` |
| **T2** | `02_imu_spi` | Ler registradores ID em `SPI2` (`1–4 MHz`) para `U301` e `U302` *(lembrar pulso dummy em `PC6` p/ `BMI088` Accel)* | `ICM-42688-P` `WHO_AM_I` (`0x75`) = **`0x47`**; `BMI088` Accel (`0x00`) = **`0x1E`**; `BMI088` Gyro (`0x00`) = **`0x0F`**; módulo da gravidade `≈ 1,00 g` em repouso e interrupções EXTI disparando | `___` | `[ ]` |
| **T3** | `03_baro_mag_i2c` | Escanear `I2C1` (`PA15/PB7`, SWD-only) e ler `U303` e `U304` | Scan encontra **`0x77`** (`MS5611`) e **`0x0C`** (`IST8310`); `MS5611` lê pressão coerente com SJC (`~940–950 hPa` @ ~600 m) e temp. ambiente; `IST8310` `WAI` (`0x00`) = **`0x10`** e responde ao giro da placa | `___` | `[ ]` |
| **T4** | `04_gnss_bridge` | Ponte USB-CDC ↔ `USART1` (`PA9/PA10`, `38400 bps` padrão ZED-F9P); ligar antena ativa em `J401` ao ar livre | *u-center* reconhece `ZED-F9P-02B`, exibe versão de firmware e satélites L1/L2 ($C/N_0 > 35\text{ dB-Hz}$); `D403` (`PPS_YEL`) pisca a `1 Hz`; `PA0` captura pulsos de `1 s`; `PB2` reseta o módulo | `___` | `[ ]` |
| **T5** | `05_microsd_spi` | Inserir cartão FAT32 em `J501`, testar `PC5` (`SD_DET`) e gravar/reler arquivo de `1 MB` via `SPI1` + DMA | `SD_DET` muda de `1` (sem cartão) para `0` (com cartão); arquivo gravado e verificado byte-a-byte no PC sem erros de CRC | `___` | `[ ]` |
| **T6** | `06_dual_can` | Chamar `HAL_PWREx_DisableUCPDDeadBattery()`; testar `FDCAN2` (`J502`) ↔ `FDCAN3` (`J503`) com cabo cruzado `H-H / L-L` e `JP501–JP504` fechados (ou contra VESC) | Sem `UCPD_DBDIS` verificar risco; com `UCPD_DBDIS=1`, troca de quadros CAN `500 kbps` / `1 Mbps` entre `CAN1` e `CAN2` com `0` erros de barramento | `___` | `[ ]` |
| **T7** | `07_rc_telem_ext` | Loopback `TX↔RX` em `J505` (`USART2`), `J506` (`LPUART1`), `J504` (`USART3`, testar também `RXINV` com receptor SBUS/CRSF) e scan em `J301`/`J302` (`I2C2/3`) + `J303` (`SPI3`) | Loopback 100% sem perda; receptor RC decodifica canais no terminal; sensores externos detectados em `J301/J302/J303` | `___` | `[ ]` |

---

## Fase 4 — Validação Estendida (Opcional — Laboratório de Eletrônica do ITA)

Quando houver acesso a um **osciloscópio** no laboratório do ITA, realizar estas verificações adicionais para fechar a caracterização de integridade de energia e sinal:

| Medição | Condição | Critério Esperado | Medido | Evidência (Placeholder) |
| :--- | :--- | :--- | :---: | :--- |
| **Ripple `+5V_BUCK` / `+5V`** | LiPo `12 V` (ou fonte) com carga típica (`~300 mA`), acoplamento AC, ponteira `1×` com mola curta de terra | `< 50 mVpp` (`f_sw ≈ 400 kHz` no `TPS54302`) | `___ mVpp` | `docs/validation/osc_buck_5v_ripple.png` |
| **Ruído `+3.3VA` vs. `+3.3V`** | Escrevendo no MicroSD (`J501`) | `+3.3VA` visivelmente mais limpo (`< 15 mVpp`) | `___ mVpp` | `docs/validation/osc_3v3a_noise.png` |
| **Cristal HSE `Y201` (`16 MHz`)** | Ponteira `10×` (`≤ 10 pF`) em `OSC_OUT` (`PF1`) | Senoide limpa `16,000 MHz` | `___ MHz` | `docs/validation/osc_hse_16mhz.png` |
| **Sinais Diferenciais `CAN1`/`CAN2`** | Tráfego ativo `500 kbps` com terminação `120 Ω` | Bordas limpas sem *ringing* excessivo; $V_{diff} \approx 2{,}0\text{ V}$ | `___ V` | `docs/validation/osc_can_bus.png` |

<!-- TODO [IMAGEM]: Captura de osciloscópio do ripple do Buck TPS54302 (+5V_BUCK / +5V) em docs/validation/osc_buck_5v_ripple.png (opcional — Lab ITA) -->
<!-- TODO [IMAGEM]: Captura de osciloscópio do cristal HSE 16 MHz (Y201) em docs/validation/osc_hse_16mhz.png (opcional — Lab ITA) -->

---

## Errata da Revisão V2.1

Registre aqui qualquer defeito elétrico, mecânico ou de documentação descoberto durante a montagem ou testes em bancada, seu *workaround* na placa atual e a correção planejada para a próxima revisão (`V2.2`).

| ID | Data | Subsistema / Ref | Sintoma / Problema Descoberto | Causa Raiz | *Workaround* na V2.1 | Ação para V2.2 |
| :---: | :---: | :--- | :--- | :--- | :--- | :--- |
| `ERR-01` | *Pendente* | *(Nenhum registrado — placa ainda não fabricada)* | — | — | — | — |
