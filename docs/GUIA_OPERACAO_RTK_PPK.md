# Guia de Operação GNSS RTK e PPK (`u-blox ZED-F9P`) — DAS V2.1

**Módulo:** `U401` — `u-blox ZED-F9P-02B` (multibanda L1/L2)  
**Status:** Referência operacional de hardware e fluxo de trabalho. Os comandos de diagnóstico em `firmware/app/src/modules/mod_gnss.c` fazem parte do *scaffold* inicial e ainda não foram testados em bancada; a gravação contínua de `UBX-RXM-RAWX`/`SFRBX` no MicroSD ainda não foi implementada no firmware.

Pinagem de `J401`, `J402`, `J505`, `J201` e LEDs `D402`/`D403`: [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md).

---

## 1. Arquitetura Diferencial (Base e Rover)

Operando de forma autônoma (sem correção diferencial), o `ZED-F9P` atinge precisão métrica (`~1,5–2,5 m`) devido a erros atmosféricos e de efemérides. Para precisão centimétrica (`1–2 cm`), utilizam-se dois receptores (Base fixa no solo + Rover na aeronave) compartilhando correções de fase da portadora:

```mermaid
flowchart TD
    SATS["Satélites GNSS (L1 / L2)"] -->|Sinais + Erro Atmosférico| BASE["Estação Base Fixa (Solo)"]
    SATS -->|Mesmos Sinais + Erro| ROVER["DAS V2.1 na Aeronave (Rover)"]
    BASE -->|Gera Correções| CORR["Mensagens RTCM 3.x\n(1005, 1074, 1084, 1094, 1124, 1230)"]
    CORR -->|Enlace RF| ROVER
    ROVER -->|Fase da Portadora| SOL["RTK Fixed (1–2 cm)"]
```

---

## 2. Acesso ao *u-center* na DAS V2.1

Na V2.1, a porta USB nativa do `ZED-F9P` foi desabilitada em hardware (`V_USB` pino 38 aterrado em `GND` para eliminar o modo de falha da V1 — ver [V1_POSTMORTEM.md](V1_POSTMORTEM.md)).

O acesso ao `U401` pelo software **u-center** é feito através do STM32 atuando como ponte serial USB-CDC ↔ `USART1` (`PA9`/`PA10`, `38400 bps` padrão de fábrica):
1. Conectar USB-C em `J201`;
2. Abrir a porta COM da placa e executar `das gnss bridge` (implementado em `mod_gnss.c`, pendente de validação em bancada);
3. Fechar o terminal e abrir a mesma porta COM no *u-center*; pressionar `SW202` (`RESET`) para sair do modo ponte.

---

## 3. Operação de uma Segunda Placa DAS V2.1 como Base de Solo

O hardware do `ZED-F9P-02B` é idêntico para Base e Rover; a função depende apenas da configuração (`CFG-TMODE-*`):

1. **Alimentação e antena:** alimentar via USB-C (`J201`) ou LiPo 2S–4S (`J101`); conectar antena ativa multibanda L1/L2 (`3,3 V`, `50 Ω`) em `J401` sobre tripé estável com céu aberto.
2. **Configuração via *u-center*:**
   - Em `TMODE3`, habilitar **Survey-In** (*Minimum Duration*: `180 s`, *Position Accuracy Limit*: `2,0 m`);
   - Habilitar mensagens RTCM3 em `UART2` (`J402`, lógica `3,3 V` estrita) ou `UART1`:
     - `1005` (posição da base) a cada `5 s`;
     - `1074` (GPS MSM4), `1084` (GLONASS MSM4), `1094` (Galileo MSM4), `1124` (BeiDou MSM4) a `1 Hz`;
     - `1230` (GLONASS code-phase biases) a cada `5 s`.
3. **Transmissão RF:** ligar o rádio transmissor em `J402` (apenas módulos `3,3 V`) ou rotear via MCU em `J505` (`TELEM_RF`, `+5V_EXT`).

---

## 4. RTK em Tempo Real vs. PPK Pós-Voo

| Critério | RTK (*Real-Time Kinematic*) | PPK (*Post-Processed Kinematic*) |
| :--- | :--- | :--- |
| **Processamento** | Tempo real durante o voo | Pós-voo em PC (`RTKLIB`) |
| **Exige enlace RF contínuo** | Sim (fluxo RTCM) | Não (requer apenas gravação local no MicroSD `J501`) |
| **Sensibilidade a perda de rádio** | Degrada para *Float* / Autônomo | Imune |
| **Indicação na placa** | `D402` (`RTK_GRN`, ativo-baixo): fixo = *Fixed*, piscando = *Float* | `D403` (`PPS_YEL`): `1 Hz` com *time lock* |
| **Precisão típica** | `1–2 cm` | `~1 cm` |

O `ZED-F9P` suporta PPK por exportar observações brutas de fase da portadora (`UBX-RXM-RAWX`) e efemérides (`UBX-RXM-SFRBX`).

---

## 5. Fluxo PPK Planejado

1. **Aeronave (Rover):** gravar no MicroSD (`J501`, `SPI1` + DMA) os pacotes binários `UBX-RXM-RAWX`, `UBX-RXM-SFRBX` e `UBX-NAV-PVT` recebidos pela `USART1` *(recurso a implementar no firmware de voo)*.
2. **Referência de solo:** arquivo estático `.ubx` de uma segunda placa DAS V2.1 em modo estático ou arquivo RINEX da estação RBMC (IBGE) mais próxima (ex.: São José dos Campos / DCTA).
3. **Processamento (`RTKLIB` / `rtkpost`):**
   - Converter `.ubx` para RINEX via `rtkconv`, quando aplicável;
   - Configurar *Positioning Mode*: **Kinematic**, *Frequencies*: **L1 + L2**, *Filter Type*: **Combined (Forward + Backward)**;
   - Exportar trajetória `.pos` / `.kml` para análise de decolagem, circuito e toque.

---

## 6. Diagrama de Conexões RTK/PPK

```mermaid
flowchart TB
    subgraph AIR["DAS V2.1 — Aeronave (Rover)"]
        ANT_R["Antena Ativa L1/L2 (3,3 V)"] --> J401_R["J401 SMA 50 Ω"]
        J401_R --> ZED_R["U401 ZED-F9P"]
        ZED_R <-->|USART1 PA9/PA10| MCU_R["U201 STM32G474RET6"]
        MCU_R -->|SPI1 + DMA| SD_R["J501 MicroSD (.ubx / logs)"]
        J402_R["J402 RTCM_UART2 (3,3 V)"] -->|UART2| ZED_R
        MCU_R <-->|USART2| J505_R["J505 TELEM_RF (5 V)"]
    end

    RADIO_R["Rádio Receptor Embarcado"] --> J402_R
    RADIO_G["Rádio Transmissor Solo"] -.->|Link RF RTCM 3.x| RADIO_R

    subgraph GND_ST["Estação de Solo (Base — Opcional)"]
        ANT_G["Antena L1/L2 em Tripé"] --> ZED_G["DAS V2.1 em Modo Base\n(J201 USB-C + Ponte u-center)"]
        ZED_G --> RADIO_G
    end
```

---

## 7. Comandos Disponíveis no Scaffold de Firmware

Definidos em `firmware/app/src/modules/mod_gnss.c` (pendentes de teste em bancada):
- `das gnss reset` — pulsa `GPS_NRST` (`PB2`);
- `das gnss dump [seg]` — exibe linhas NMEA / contagem de bytes da `USART1`;
- `das gnss pps [seg]` — conta pulsos `1 Hz` em `PA0` e mede intervalo em `ms`;
- `das gnss bridge` — encaminhamento transparente USB-C ↔ `USART1`.

Presets de configuração do *u-center* (`10 Hz` `NAV-PVT` + `RAWX`/`SFRBX`) serão anexados após a validação em bancada do `U401`.
