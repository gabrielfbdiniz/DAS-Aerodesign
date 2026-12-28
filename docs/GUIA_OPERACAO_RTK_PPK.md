# Guia de Operação e Arquitetura: GNSS RTK e PPK (`u-blox ZED-F9P`)

**Sistema:** DAS V2.1 (AeroDesign — ITA)  
**Módulo GNSS:** `U401` — `u-blox ZED-F9P-02B` (Multibanda L1/L2)  
**Status:** 🟡 Guia operacional de referência — comandos e exemplos de firmware serão atualizados conforme o desenvolvimento dos códigos de teste em [firmware/README.md](../firmware/README.md).

> **Pinagem de conectores (`J401`, `J402`, `J505`, `J201`) e LEDs (`D402`, `D403`):** consulte [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md).

---

## 1. Por que o RTK Precisa de uma Estação de Solo?

O receptor **`u-blox ZED-F9P-02B`** (`U401`) opera nas frequências **L1 (`1575,42 MHz`)** e **L2 (`1227,60 MHz`)**. Porém, voando de forma autônoma (apenas a placa no avião, sem correção diferencial), a precisão absoluta permanece métrica (**`~1,5–2,5 m`**) devido a atrasos na ionosfera/troposfera e pequenos erros de órbita e relógio dos satélites.

Para atingir precisão centimétrica (**`1–2 cm`**), usa-se geodésia diferencial com dois receptores:

```mermaid
flowchart TD
    SATS["Satélites GNSS (L1 / L2)"] -->|Sinais + Erro Atmosférico| BASE["Estação Base Fixa (Solo)"]
    SATS -->|Mesmos Sinais + Erro| ROVER["DAS V2.1 na Aeronave (Rover)"]
    BASE -->|Calcula Correções| CORR["Mensagens RTCM 3.x\n(1005, 1074, 1084, 1094, 1124, 1230)"]
    CORR -->|Enlace RF / Rádio| ROVER
    ROVER -->|Subtrai Erros + Fase da Portadora| SOL["RTK Fixed (1–2 cm)"]
```

---

## 2. Acesso ao *u-center* na DAS V2.1 (Ponte USB-CDC ↔ `USART1`)

> **⚠️ Diferença importante em relação à V1:** Na DAS V2.1, a porta USB nativa do `ZED-F9P` está **desabilitada em hardware** (`V_USB` pino 38 ligado diretamente ao `GND` para eliminar o risco de sobretensão — ver [V1_POSTMORTEM.md](V1_POSTMORTEM.md)).

Para configurar ou inspecionar o `U401` pelo software oficial **u-center** no PC:
1. Conecte o cabo USB-C em **`J201`**;
2. Abra o terminal serial na porta COM da placa (`DAS V2.1 AeroDesign ITA`) e digite **`das gnss bridge`** (ativa a ponte transparente **USB-CDC ↔ `USART1`** nos pinos `PA9`/`PA10`, `38400 bps` padrão de fábrica do `ZED-F9P`);
3. Feche o terminal serial e abra a mesma porta COM no *u-center* (para sair do modo ponte, pressione `SW202` `RESET`).

---

## 3. Usando uma Segunda Placa DAS V2.1 como Estação Base de Solo

O `ZED-F9P-02B` não possui variante física diferente para Base ou Rover; o modo é configurado apenas por registradores (`CFG-TMODE-*`).

### Procedimento Operacional (Modo Base):
1. **Alimentação:** conectar USB-C (`J201`) a um notebook ou *powerbank* `5 V` (ou bateria 2S–4S em `J101`).
2. **Antena:** rosquear antena GNSS ativa multibanda L1/L2 (`3,3 V`, `50 Ω`) no conector SMA **`J401`** montada em tripé estável com céu aberto.
3. **Configuração via *u-center* (usando `das gnss bridge`):**
   - `View → Configuration View → TMODE3`: selecionar **Survey-In** (*Minimum Duration*: `180 s`, *Position Accuracy Limit*: `2,0 m`);
   - Habilitar mensagens RTCM3 na `UART2` (`J402`) ou `UART1` conforme o rádio usado:
     - `1005` (posição da base) a cada `5 s`;
     - `1074` (GPS MSM4), `1084` (GLONASS MSM4), `1094` (Galileo MSM4), `1124` (BeiDou MSM4) a `1 Hz`;
     - `1230` (GLONASS code-phase biases) a cada `5 s`.
4. **Transmissão RF:** conectar o rádio de solo compatível (`3,3 V` em **`J402`** `RTCM_UART2`, ou via MCU em **`J505`** `TELEM_RF` se o rádio for `5 V`).

---

## 4. RTK em Tempo Real vs. PPK Pós-Voo

| Característica | RTK (*Real-Time Kinematic*) | PPK (*Post-Processed Kinematic*) |
| :--- | :--- | :--- |
| **Momento do Cálculo** | Em tempo real durante o voo | Pós-voo no computador (`RTKLIB`) |
| **Exige Link de Rádio em Voo** | Sim (fluxo RTCM contínuo) | **Não** (apenas gravação local no MicroSD `J501`) |
| **Imunidade a Queda de Rádio** | Degrada para *Float* / Autônomo | **Totalmente imune** |
| **Indicação Visual na Placa** | `D402` (`RTK_GRN`, ativo-baixo): fixo = *Fixed*, piscando = *Float* | `D403` (`PPS_YEL`): pulsa `1 Hz` com *time lock* |
| **Precisão Típica** | `1–2 cm` | Sub-centimétrica a `~1 cm` |

O `ZED-F9P` permite PPK porque exporta observações brutas de **fase da portadora (*Carrier Phase*)** nas mensagens **`UBX-RXM-RAWX`** e efemérides **`UBX-RXM-SFRBX`** (indisponíveis em receptores GNSS comuns de código C/A).

---

## 5. Fluxo PPK Pós-Voo com a DAS V2.1

1. **Na aeronave (Rover):** configurar o firmware do `STM32G474RET6` para gravar em binário no cartão MicroSD (**`J501`**, `SPI1` + DMA) os pacotes `UBX-RXM-RAWX`, `UBX-RXM-SFRBX` e `UBX-NAV-PVT` recebidos pela `USART1`.
2. **Dados de referência da Base:**
   - **Opção A (Base própria):** arquivo estático `.ubx` gravado simultaneamente pela segunda placa DAS V2.1 no solo;
   - **Opção B (Rede IBGE — RBMC):** arquivo estático público RINEX da estação RBMC mais próxima (ex.: região de São José dos Campos / DCTA).
3. **Processamento no `RTKLIB` (`rtkpost`):**
   - Converter `.ubx` para RINEX (via `rtkconv`) se necessário;
   - Carregar observações do Rover, da Base e arquivos de navegação;
   - Configurar *Positioning Mode:* **Kinematic**, *Frequencies:* **L1 + L2**, *Filter Type:* **Combined (Forward + Backward)**;
   - Exportar trajetória `.pos` / `.kml` para análise de decolagem, trajetória e toque na pista.

---

## 6. Diagrama de Integração RTK/PPK na DAS V2.1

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

## 7. Comandos de Teste no Firmware Zephyr

Os comandos de diagnóstico do `U401` já estão implementados em [firmware/app/src/modules/mod_gnss.c](../firmware/app/src/modules/mod_gnss.c):
- `das gnss reset` — pulsa reset de hardware (`PB2`);
- `das gnss dump 5` — exibe linhas NMEA recebidas na `USART1`;
- `das gnss pps 5` — conta pulsos `1 Hz` no pino `PA0`;
- `das gnss bridge` — ativa a ponte transparente USB-C ↔ `USART1` para configuração no *u-center*.

*(Espaço reservado para anexar os presets `.txt` do u-center — taxa `10 Hz` NAV-PVT + `RAWX`/`SFRBX` — após a validação em bancada.)*
