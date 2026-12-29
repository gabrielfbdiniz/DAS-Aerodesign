# AGENTS.md — DAS V2.1 (AeroDesign ITA)

Instruções operacionais para agentes de IA atuando neste repositório.

## 1. Mapa do Repositório e Estado Real

| Diretório | Conteúdo | Estado Real |
| :--- | :--- | :--- |
| `hardware/` | Projeto KiCad 10 (`DAS_V2.kicad_pro`, 6 folhas `.kicad_sch`, `DAS_V2.kicad_pcb` 4L `60 × 100 mm`) | Revisado (`ERC = 0`, `DRC = 0`), pronto para fabricação. **Ainda não fabricado nem energizado.** |
| `hardware/manufacturing/V2.1/` | Gerbers ZIP (JLCPCB `JLC04161H-3313`, ENIG), BOM completa, BOM Mouser (`63` linhas placa + `3` chicotes) e POS | Gerado e sincronizado com o CAD atual. |
| `firmware/` | Board Zephyr RTOS v4.1.0 (`boards/ita/das_v2_1/`) + app de *bring-up* com 8 módulos Shell USB-C (`app/src/modules/`) | **Scaffold inicial.** Compila para `das_v2_1`, mas **nunca foi gravado nem validado em hardware**. `das_protocol.h` não é incluído por nenhum `.c`. |
| `software/` | Ferramentas offline em Python (`protocol.py`, `simulator.py`, `analytics.py`, `exporter.py`, `app.py`, `cli_export.py`) | **Protótipo offline** testado apenas com dados sintéticos. Ainda não integrado ao firmware. |
| `docs/` | Pinagem, ADRs, post-mortem V1, changelog, manufatura, bring-up, guia RTK/PPK e especificação de protocolo | Documentação de referência da revisão V2.1. |

## 2. Invariantes de Hardware (Não Violar)

1. **Referência de pinagem:** `docs/INTERFACES_AND_PINOUT.md` é a referência do projeto. Nunca altere atribuição de pinos sem atualizar simultaneamente os esquemáticos KiCad, a PCB, `firmware/boards/ita/das_v2_1/das_v2_1.dts` e `docs/INTERFACES_AND_PINOUT.md`.
2. **`ZED-F9P` (`U401`) `V_USB` (pino 38):** deve permanecer ligado diretamente a `GND` (`USB_DM`/`USB_DP` desconectados). Nunca ligar `V_USB` em `5 V` nem em divisor alimentado sem `VCC` (causa de falha permanente na V1).
3. **Pull-downs *dead-battery* em `PB4`/`PB6`:** `PB4` (`CAN2_TX`) e `PB6` (`CAN1_TX`) exigem `LL_PWR_DisableDeadBatteryPD()` (`PWR->CR3 |= PWR_CR3_UCPD_DBDIS`) antes de habilitar `FDCAN2`/`FDCAN3` (implementado em `firmware/boards/ita/das_v2_1/board.c` via `SYS_INIT(..., PRE_KERNEL_1, 0)`).
4. **Debug SWD apenas:** manter JTAG desabilitado para liberar `PA15` (`I2C1_SCL`), `PB3` (`CAN2_RX`) e `PB4` (`CAN2_TX`).
5. **Pinos `TT_a` em `J504` (`RC_IN`):** `PB10` e `PB11` têm máximo absoluto de `3,6 V` (não são `5 V`-tolerantes). Manter `U503` (`USBLC6-2SC6`) e `C507` referenciados em `+3.3V` e `R509`/`R510` em `1 kΩ`.
6. **Símbolos e footprints KiCad:** nunca usar `Simulation_SPICE:*` em placas (causou inversão de pinagem em `Q1` na V1). Conferir pino a pino `G/S/D` e polaridades contra o datasheet.
7. **DFM manual:** manter passivos discretos em `0603`+ (`HandSolder`, exceto `C406` na microstrip RF `50 Ω`), acabamento **ENIG**, e `C102` em polímero condutivo `KO-CAP` (`35 V`, nunca tântalo $\text{MnO}_2$ na entrada LiPo 4S).
8. **Memória DMA no `STM32G474`:** buffers de DMA devem ser alocados em `SRAM1`/`SRAM2` (`0x2000 0000`, `96 KB`), nunca em `CCM SRAM` (`0x1000 0000`, `32 KB`).
9. **Pull-ups I2C e polaridades:** manter exatamente um par de pull-ups `4,7 kΩ` por barramento (`I2C1`, `I2C2`, `I2C3`); `RTK_STAT` (`D402`) é ativo-baixo; `D205` (`1N4148W`) é obrigatório na alimentação de `D203` (`SK6812MINI`) para atender $V_{IH}$ a partir de `3,3 V`.
10. **Higiene CAD:** manter bibliotecas customizadas dentro de `hardware/` (`DAS_V2.pretty/`) e nunca commitar `*.lck`, `*-backups/` ou arquivos temporários. Qualquer mudança elétrica exige `ERC = 0`, `DRC = 0` e incremento de revisão (`V2.1` → `V2.2`).

## 3. Comandos de Build e Teste

### Firmware (Zephyr RTOS v4.1.0, workspace externo em `C:\zephyr_das` ou `~/zephyr_das`)
```powershell
# Windows — setup único (fora do OneDrive):
.\firmware\tools\setup_windows.ps1

# Windows — build incremental (.c/.h):
.\firmware\tools\build.ps1

# Windows — build limpo (obrigatório após alterar .dts, prj.conf ou CMakeLists.txt):
.\firmware\tools\build.ps1 -Clean
```
```bash
# Linux / WSL2 (dentro de ~/zephyr_das com .venv ativo):
west build -p auto -b das_v2_1 das-firmware/app
```

### Software (Python 3.10+, ambiente local em `software/.venv`)
```powershell
# Testes unitários (protocolo, CRC-16, FFT, exportação CSV):
.\software\.venv\Scripts\python.exe -m unittest discover -s software/tests -v

# Gerar voo sintético e exportar CSVs:
.\software\.venv\Scripts\python.exe software\cli_export.py --simulate software\flight_logs\demo.bin -o software\exports\demo

# Interface Streamlit offline:
.\software\.venv\Scripts\streamlit.exe run software\app.py
```

## 4. O Que Ainda Não Está Validado (Não Assumir Como Pronto)

- **Hardware V2.1:** ainda não fabricado, montado ou energizado; nenhuma medição de bancada (tensões, ripple, consumo, HSE, RF) foi executada.
- **Firmware:** todos os 8 módulos em `firmware/app/src/modules/` (incluindo `das gnss bridge`, `das rc sbus`, `das can loopback` e `mod_ui` bit-bang `DWT`) foram apenas compilados; podem exigir ajustes no primeiro *bring-up*.
- **Protocolo e logging de voo:** `das_protocol.h` ainda não é usado pelo firmware; não existem ainda gravação contínua `.bin` em voo, telemetria RF binária, EKF, leitura VESC nem nós CAN2.
- **Software:** testado apenas com o gerador sintético (`simulator.py`); comunicação serial real (`telemetry_link.py`) contra a placa física ainda não foi exercitada.
- **Nota de protocolo:** ao editar `msg_id` ou structs binárias, atualizar juntos `docs/PROTOCOL_AND_LOG_FORMAT.md`, `firmware/app/src/das_protocol.h` e `software/das_core/protocol.py` e rodar `unittest`.
