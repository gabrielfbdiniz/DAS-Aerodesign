# Procedimento de Bancada (*Bring-up*), Validação e Errata — DAS V2.1

**Status:** Esquemático e layout 4L concluídos; fabricação, montagem e execução deste roteiro ainda pendentes.

O roteiro está dividido em duas camadas de instrumentação:
- **Bancada básica (equipe):** multímetro, cabo USB-C, ST-Link e computador (Fases 1 a 3);
- **Bancada estendida (Lab de Eletrônica do ITA):** fonte com limite de corrente e osciloscópio (Fase 2.2 e Fase 4).

Referência de pinos, LEDs e conectores: [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md).  
*Nota:* registros fotográficos da placa montada (`docs/validation/`) e capturas de osciloscópio serão adicionados após a montagem física da primeira unidade.

---

## Fase 1 — Inspeção Visual e Teste de Curtos (Sem Energia)

Não energize a placa antes de concluir todos os itens abaixo.

### 1.1 Inspeção Visual (Lupa / Macro)
- [ ] Pino 1 confirmado em: `U101`, `U102`, `U103`, `U201`, `U202`, `U301`, `U302`, `U303`, `U304`, `U401`, `U501`, `U502`, `U503`.
- [ ] Polaridade confirmada em: `C102` (polímero `KO-CAP` `47 µF / 35 V` — barra = `+` em `VBAT_PROT`), `D101–D104`, `D201–D205`, `D401–D403`, `D501`, `D502`.
- [ ] `J101` (`XT30`): terminal chanfrado (`-`, Pad 1) em `GND`; terminal plano (`+`, Pad 2) em `VBAT_RAW`.
- [ ] Ausência de pontes de solda entre pinos adjacentes em `U201` (`LQFP-64`), `J201` (`USB-C`) e `U202`/`U503` (`SOT-23-6`).
- [ ] Resíduos de fluxo limpos sem introduzir fluxo ou álcool no furo de pressão de `U303` (`MS5611`).

### 1.2 Resistência para `GND` (Placa Desenergizada, Sem Periféricos/MicroSD)

Ponta preta em `GND`, ponta vermelha no trilho. Leituras próximas a `0–10 Ω` indicam curto-circuito — não energizar até localizar e corrigir.

| Trilho | Ponto de Medição | Critério (Sem Curto) | Medido (`Ω`) | Status |
| :--- | :--- | :--- | :---: | :---: |
| `VBAT_RAW` | `J101` Pad 2 (`+`) | `> 10 kΩ` | `___` | `[ ]` |
| `VBAT_PROT` | Terminal `+` de `C102` | `> 10 kΩ` | `___` | `[ ]` |
| `+5V_BUCK` | Saída de `L101` / ânodo de `D101` | `> 5 kΩ` | `___` | `[ ]` |
| `+5V` | Cátodo de `D101` ou `D104` | `> 1 kΩ` | `___` | `[ ]` |
| `+5V_EXT` | `J505` Pino 1 | `> 1 kΩ` (`< 1 Ω` até `+5V` via `F101`) | `___` | `[ ]` |
| `+3.3V` | `J202` Pino 1 (`SWD 3V`) | `> 500 Ω` | `___` | `[ ]` |
| `+3V3_EXT` | `J301` Pino 1 | `> 500 Ω` (`< 2 Ω` até `+3.3V` via `F102`) | `___` | `[ ]` |
| `+3.3VA` | Terminal `+3.3VA` de `C113` ou `C301` | `> 1 kΩ` | `___` | `[ ]` |
| `VDDA` | Terminal `VDDA` de `C210` ou `C211` | `> 1 kΩ` (`< 2 Ω` até `+3.3VA` via `FB201`) | `___` | `[ ]` |
| `VBUS` | Ânodo de `D104` ou terminal `VBUS` de `C212` | `> 10 kΩ` | `___` | `[ ]` |

---

## Fase 2 — Energização Segura e Validação DC

### 2.1 Primeira Energização (Via USB-C — Sem Bateria)

> [!CAUTION]
> Não faça a primeira energização conectando uma bateria LiPo diretamente em `J101`. Sem limitador de corrente, um curto oculto na placa vaporiza trilhas instantaneamente.

1. Alimente a placa primeiro por **`J201` (USB-C)** em um *hub* USB ou porta USB de PC (corrente limitada a `500 mA`).
2. Verifique imediatamente temperatura anormal (por aproximação) em `U102`, `U103`, `U201` e `U401`. Se algum CI aquecer nos primeiros segundos, desconecte imediatamente.
3. Confirmar acendimento do LED verde `D201` (`PWR_GRN`) e registrar a coluna **USB-C** da tabela 2.3.

### 2.2 Validação do Estágio Buck (`U101`) com Fonte Externa / Bateria
- **Com fonte de bancada (recomendado — Lab ITA):** configurar `12,0 V` com limite de corrente de `150–200 mA` antes de conectar em `J101`. Com a placa sem periféricos externos, o consumo em repouso deve ficar abaixo de `180 mA`.
- **Sem fonte de bancada (LiPo 2S/3S):** só conectar a LiPo em `J101` após aprovação completa da etapa USB-C e confirmação da ausência de curto em `VBAT_RAW`, `VBAT_PROT` e `+5V_BUCK`. Na primeira ligação com LiPo, inserir em série no positivo um resistor de `10 Ω / 2 W` ou fusível rápido de `500 mA`.

### 2.3 Tensões DC — Esperado vs. Medido

| Trilho | Ponto de Medição | Esperado (Só USB-C) | Medido (USB-C) | Esperado (LiPo 3S `11,1–12,6 V`) | Medido (LiPo) | Status |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| `VBAT_RAW` | `J101` Pad 2 (`+`) | `0 V` | `___ V` | `11,1 – 12,6 V` | `___ V` | `[ ]` |
| `VBAT_PROT` | Terminal `+` de `C102` | `0 V` | `___ V` | `VBAT_RAW − < 0,05 V` | `___ V` | `[ ]` |
| `+5V_BUCK` | Saída `L101` / ânodo `D101` | `0 V` *(bloqueado por `D101`)* | `___ V` | `5,15 – 5,42 V` *(nom. `5,29 V`)* | `___ V` | `[ ]` |
| `+5V` | Cátodo `D101` | `4,50 – 4,75 V` | `___ V` | `4,85 – 5,10 V` | `___ V` | `[ ]` |
| `+5V_EXT` | `J505` Pino 1 | `= +5V` | `___ V` | `= +5V` | `___ V` | `[ ]` |
| `+3.3V` | `J202` Pino 1 | `3,23 – 3,37 V` | `___ V` | `3,23 – 3,37 V` | `___ V` | `[ ]` |
| `+3V3_EXT` | `J301` Pino 1 | `= +3.3V` | `___ V` | `= +3.3V` | `___ V` | `[ ]` |
| `+3.3VA` | Terminal `+3.3VA` de `C113` | `3,23 – 3,37 V` | `___ V` | `3,23 – 3,37 V` | `___ V` | `[ ]` |
| `VDDA` | Terminal `VDDA` de `C210` | `= +3.3VA` | `___ V` | `= +3.3VA` | `___ V` | `[ ]` |
| OR-ing (`VBUS`) | Ânodo `D104` com LiPo e USB desconectado | — | — | `0,00 V` *(sem *back-feeding*)* | `___ V` | `[ ]` |

---

## Fase 3 — Gravação, Clock HSE e Testes por Subsistema

Os comandos abaixo pertencem ao *scaffold* inicial de *bring-up* em [firmware/README.md](../firmware/README.md) (Zephyr RTOS v4.1.0), que ainda será exercitado pela primeira vez em hardware nesta etapa.

### 3.1 Primeira Gravação (USB-C DFU ou SWD) e Validação do HSE (`Y201 16 MHz`)
1. **Via USB-C DFU:** segurar `SW201` (`BOOT0`), pressionar e soltar `SW202` (`RESET`) e soltar `SW201`. O PC deve enumerar `STM32 BOOTLOADER` em `J201`. Gravar `zephyr.bin` em `0x08000000` via `dfu-util` ou STM32CubeProgrammer. *(Alternativa: ST-Link em `J202` `1:3.3V / 2:SWDIO / 3:SWCLK / 4:GND / 5:NRST`.)*
2. **Validação indireta do cristal HSE (`Y201`):** o DeviceTree `das_v2_1.dts` configura HSE `16 MHz` → PLL `170 MHz` sem fallback para HSI. Se `D202` (`PC13`) piscar a `1 Hz`, a porta serial USB-CDC enumerar e `das info` reportar `SYSCLK: 170000000 Hz` por mais de `10 min` sem queda, o circuito de clock (`Y201`, `C201`, `C202`) e a USB (`J201`, `U202`) estão validados.
3. Confirmar reentrada em DFU por software via comando `das dfu`.

### 3.2 Matriz de Testes Funcionais (`das> `)

| Teste | Comando(s) | Procedimento | Critério de Aprovação | Resultado | Status |
| :---: | :--- | :--- | :--- | :--- | :---: |
| **T0** | `das info` / `das dfu` | Conferir `SYSCLK`, estabilidade USB-CDC `> 10 min` e salto DFU | `170000000 Hz`, porta COM estável, reenumeração `STM32 BOOTLOADER` | `___` | `[ ]` |
| **T1** | `das ui test` | Sequência em `D202`, `D203` (`SK6812MINI`) e `BZ201` (`PA1`) | RGB alterna R → G → B → Off; bip limpo a `2,7 kHz`; `D202` pisca `1 Hz` | `___` | `[ ]` |
| **T2** | `das imu status`<br>`das imu read` | Consultar `U301` (`ICM-42688-P`) e `U302` (`BMI088`) em `SPI2` | Todos `OK`; `|g| ≈ 1,00` em repouso; variação coerente ao girar a placa | `___` | `[ ]` |
| **T3** | `i2c scan i2c@40005400`<br>`das baro` / `das mag` | Varrer `I2C1` (`PA15`/`PB7`) e ler `U303` e `U304` | Scan encontra `0x77` e `0x0C`; `MS5611` lê pressão coerente (`~940–950 hPa` em SJC); `IST8310` retorna `WAI=0x10` e `|B|` coerente (`~23–50 µT`) | `___` | `[ ]` |
| **T4** | `das gnss dump`<br>`das gnss pps`<br>`das gnss bridge` | Ler `USART1`, testar `das gnss reset`, conectar antena ativa `3,3 V` em `J401` ao ar livre e abrir no *u-center* | `dump` exibe NMEA; *u-center* detecta `ZED-F9P-02B` com L1/L2 ($C/N_0 > 35\text{ dB-Hz}$); `D403` pisca `1 Hz` e `das gnss pps` conta `5` pulsos em `5 s` | `___` | `[ ]` |
| **T5** | `das sd detect`<br>`das sd test` | Inserir cartão FAT32 em `J501`, testar `PC5` (`SD_DET`) e escrita/leitura `16 KB` | `SD_DET` alterna `AUSENTE → INSERIDO`; `/SD:/das_test.bin` gravado e verificado sem erro | `___` | `[ ]` |
| **T6** | `das can status`<br>`das can loopback` | Ligar `CAN1_H↔CAN2_H` e `CAN1_L↔CAN2_L` entre `J502` e `J503` com `JP501–JP504` fechados (ou testar com VESC via `das can monitor 1 10`) | `LOOPBACK DUAL CAN OK` (valida `UCPD_DBDIS`, `U501`, `U502`, `J502` e `J503`) | `___` | `[ ]` |
| **T7** | `das rc sbus 5`<br>`das uart loopback telem`<br>`das uart loopback exp` | Conectar receptor `SBUS` `3,3 V` em `J504` pino 3; fechar jumper `TX↔RX` em `J505` e `J506` | Canais `SBUS` respondem aos sticks (`FS:0 LOST:0`); loopbacks de `J505` e `J506` retornam `OK` | `___` | `[ ]` |

---

## Fase 4 — Caracterização Estendida (Opcional — Lab de Eletrônica do ITA)

Medições recomendadas quando houver osciloscópio disponível:

| Medição | Condição | Critério | Medido |
| :--- | :--- | :--- | :---: |
| Ripple `+5V_BUCK` / `+5V` | LiPo `12 V` (ou fonte) sob carga típica (`~300 mA`), acoplamento AC, ponteira `1×` com mola curta | `< 50 mVpp` (`f_sw ≈ 400 kHz`) | `___ mVpp` |
| Ruído `+3.3VA` vs. `+3.3V` | Escrita contínua no MicroSD (`J501`) | `+3.3VA < 15 mVpp`, visivelmente mais limpo que `+3.3V` | `___ mVpp` |
| Cristal HSE (`Y201`) | Ponteira `10×` (`≤ 10 pF`) em `OSC_OUT` (`PF1`) | Senoide limpa em `16,000 MHz` | `___ MHz` |
| Sinais `CAN1` / `CAN2` | Tráfego ativo `500 kbps` com terminação `120 Ω` | Bordas limpas sem *ringing* excessivo; $V_{diff} \approx 2{,}0\text{ V}$ | `___ V` |

---

## Errata da Revisão V2.1

Registrar aqui defeitos elétricos, mecânicos ou de firmware encontrados durante montagem e bancada:

| ID | Data | Ref / Subsistema | Sintoma | Causa Raiz | *Workaround* na V2.1 | Ação para V2.2 |
| :---: | :---: | :--- | :--- | :--- | :--- | :--- |
| `ERR-01` | — | *Nenhum item registrado (placa ainda não fabricada)* | — | — | — | — |
