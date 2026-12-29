# Especificação de Protocolo Binário e Formato de Log — DAS V2.1

**Status:** Especificação em rascunho (`v1`). O codificador/decodificador e a exportação `.csv` estão implementados e testados com dados sintéticos em [software/das_core/protocol.py](../software/das_core/protocol.py). O espelho em C existe em [firmware/app/src/das_protocol.h](../firmware/app/src/das_protocol.h), mas **ainda não está incluído nem utilizado pelos módulos de *bring-up* do firmware**.

Qualquer alteração em `msg_id` ou layout de *struct* deve manter sincronizados este documento, `firmware/app/src/das_protocol.h` e `software/das_core/protocol.py`.

---

## 1. Diretrizes do Formato

- **Enquadramento único para MicroSD (`.bin`) e enlaces seriais (`J505` RF / `J201` USB):** no MicroSD (`J501`), o objetivo é gravar pacotes em alta taxa (`200–1000 Hz` IMU, `10 Hz` GNSS, `50 Hz` VESC/RC/CAN2); no enlace RF (`J505`), transmitir uma seleção decimada (`5–10 Hz`) compatível com modems de `57.600 bps`.
- **Binário *little-endian* com CRC-16/CCITT-FALSE:** permite ressincronização automática após perda de pacote no rádio ou corte abrupto de alimentação no pouso.
- **Comandos de solo (`0x80–0x8F`):** previstos para zeramento de referências (`CMD_CAL_ZERO`), abertura/fechamento seguro de log (`CMD_LOG_START`/`CMD_LOG_STOP`) e marcação de eventos (`CMD_MARK_EVENT`) sem abrir a fuselagem.

---

## 2. Estrutura do Quadro (Frame)

Todos os campos multibyte são **Little-Endian** (`<` em `struct` do Python; padrão nativo ARM Cortex-M4).

| Offset | Tamanho (B) | Campo | Tipo | Descrição |
| :---: | :---: | :--- | :---: | :--- |
| `0` | `1` | `sync1` | `uint8` | `0xDA` |
| `1` | `1` | `sync2` | `uint8` | `0x52` |
| `2` | `1` | `version` | `uint8` | Versão do protocolo (`0x01`) |
| `3` | `1` | `msg_id` | `uint8` | Identificador da mensagem (Seção 3) |
| `4` | `2` | `payload_len` | `uint16` | Tamanho do `payload` em bytes (`0..240`) |
| `6` | `4` | `timestamp_ms` | `uint32` | Tempo desde o boot em `ms` (`k_uptime_get_32()`) |
| `10` | `N` | `payload` | `bytes` | Estrutura compactada (*packed*) correspondente ao `msg_id` |
| `10+N` | `2` | `crc16` | `uint16` | **CRC-16/CCITT-FALSE** (`poly=0x1021`, `init=0xFFFF`) calculado sobre os bytes `2 .. (9+N)` |

Overhead fixo por quadro: `12 bytes`.

---

## 3. Catálogo de Mensagens (`msg_id`)

### 3.1 Telemetria e Log (Placa → MicroSD / Solo)

| `msg_id` | Nome | Payload (B) | Taxa SD (Alvo) | Taxa RF (Alvo) | Campos (Little-Endian) |
| :---: | :--- | :---: | :---: | :---: | :--- |
| `0x01` | `MSG_HEALTH` | `16` | `2 Hz` | `2 Hz` | `state (u8)`, `sensor_mask (u16)`, `fault_mask (u16)`, `flight_id (u16)`, `sd_free_mb (u16)`, `cpu_temp_c10 (i16)`, `loop_hz (u16)`, `flags (u8)`, `reserved (u16)` |
| `0x02` | `MSG_IMU` | `28` | `200–1000 Hz` | `5 Hz` | `imu_id (u8: 0=ICM42688, 1=BMI088)`, `reserved (u8)`, `temp_c100 (i16)`, `ax,ay,az (3×f32 m/s²)`, `gx,gy,gz (3×f32 rad/s)` |
| `0x03` | `MSG_BARO_MAG` | `24` | `50 Hz` | `5 Hz` | `press_pa (f32)`, `temp_c (f32)`, `alt_qfe_m (f32)`, `mx_ut (f32)`, `my_ut (f32)`, `mz_ut (f32)` |
| `0x04` | `MSG_GNSS` | `36` | `10 Hz` | `2–5 Hz` | `lat_e7 (i32)`, `lon_e7 (i32)`, `alt_msl_mm (i32)`, `vn_mms (i32)`, `ve_mms (i32)`, `vd_mms (i32)`, `hacc_mm (u32)`, `vacc_mm (u32)`, `fix_type (u8)`, `carr_soln (u8: 0=No,1=Float,2=Fixed)`, `num_sv (u8)`, `flags (u8)` |
| `0x05` | `MSG_VESC_CAN1` | `24` | `50 Hz` | `5 Hz` | `erpm (i32)`, `i_motor_a (f32)`, `i_batt_a (f32)`, `v_batt_v (f32)`, `duty (f32)`, `temp_fet_c10 (i16)`, `temp_mot_c10 (i16)` |
| `0x06` | `MSG_RC_SBUS` | `20` | `50 Hz` | `5 Hz` | `ch[8] (8×u16 raw 0..2047)`, `flags (u8: bit0=failsafe, bit1=frame_lost)`, `rssi (u8)`, `reserved (u16)` |
| `0x07` | `MSG_AIRDATA_CAN2` | `24` | `50 Hz` | `5 Hz` | `dp_pa[4] (4×f32, 4 Pitots CAN2)`, `tas_mps (f32)`, `aoa_deg (f32)` |
| `0x08` | `MSG_SURFACES_CAN2` | `20` | `50 Hz` | `5 Hz` | `elev_deg (f32)`, `ail_deg (f32)`, `rud_deg (f32)`, `flap_deg (f32)`, `load_factor_g (f32)` |
| `0x09` | `MSG_ATTITUDE` | `16` | `100 Hz` | `10 Hz` | `roll_deg (f32)`, `pitch_deg (f32)`, `yaw_deg (f32)`, `alt_fused_m (f32)` |
| `0x0A` | `MSG_EVENT` | `8` | Sob demanda | Imediato | `event_code (u16)`, `arg (u32)`, `reserved (u16)` |

### 3.2 Máscara de Sensores (`sensor_mask` em `MSG_HEALTH`)

| Bit | Máscara | Subsistema |
| :---: | :---: | :--- |
| `0` | `0x0001` | `U301` `ICM-42688-P` (`SPI2`) |
| `1` | `0x0002` | `U302` `BMI088` (`SPI2`) |
| `2` | `0x0004` | `U303` `MS5611` (`I2C1`) |
| `3` | `0x0008` | `U304` `IST8310` (`I2C1`) |
| `4` | `0x0010` | `U401` `ZED-F9P` (`USART1`) |
| `5` | `0x0020` | `J501` MicroSD (`SPI1` montado) |
| `6` | `0x0040` | `J502` CAN1 VESC (`FDCAN2`) |
| `7` | `0x0080` | `J503` CAN2 Sensores (`FDCAN3`) |
| `8` | `0x0100` | `J504` RC SBUS (`USART3`) |

### 3.3 Estados (`state` em `MSG_HEALTH`)
- `0`: `IDLE`
- `1`: `CALIBRATING`
- `2`: `LOGGING`
- `3`: `FAULT` (detalhado em `fault_mask`)

### 3.4 Comandos (Solo → Placa via `J505` ou `J201`)

| `msg_id` | Nome | Payload (B) | Ação Prevista |
| :---: | :--- | :---: | :--- |
| `0x80` | `CMD_PING` | `4` (`seq u32`) | Responde com `MSG_CMD_ACK` |
| `0x81` | `CMD_CAL_ZERO` | `4` (`mask u32`: bit0=QFE, bit1=Pitot, bit2=Attitude Tare) | Zera referências no solo |
| `0x82` | `CMD_LOG_START` | `4` (`flight_id u32`, `0`=auto) | Cria `FLIGHT_XXX.bin` no SD e inicia gravação |
| `0x83` | `CMD_LOG_STOP` | `4` (`reserved u32`) | Executa `fs_sync()` e fecha o arquivo atual |
| `0x84` | `CMD_MARK_EVENT` | `4` (`event_code u32`: `1`=Decolagem, `2`=Manobra, `3`=Pouso, `4`=Anomalia) | Grava `MSG_EVENT` no log |
| `0x8F` | `MSG_CMD_ACK` | `8` (`ack_msg_id u8`, `result u8: 0=OK`, `reserved u16`, `detail u32`) | Confirmação de comando |

---

## 4. Exportação `.csv` (`software/das_core/exporter.py`)

A conversão de `.bin` gera um arquivo `.csv` por subsistema (UTF-8, delimitador `,`, unidades SI no cabeçalho):
- `imu_icm42688.csv`: `time_s,ax_mps2,ay_mps2,az_mps2,gx_rads,gy_rads,gz_rads,temp_c`
- `imu_bmi088.csv`: `time_s,ax_mps2,ay_mps2,az_mps2,gx_rads,gy_rads,gz_rads,temp_c`
- `baro_mag.csv`: `time_s,press_pa,temp_c,alt_qfe_m,mx_ut,my_ut,mz_ut`
- `gnss.csv`: `time_s,lat_deg,lon_deg,alt_msl_m,vn_mps,ve_mps,vd_mps,v_ground_mps,hacc_m,vacc_m,fix_type,carr_soln,num_sv`
- `vesc_can1.csv`: `time_s,erpm,i_motor_a,i_batt_a,v_batt_v,power_w,duty,temp_fet_c,temp_mot_c`
- `rc_sbus.csv`: `time_s,ch1,ch2,ch3,ch4,ch5,ch6,ch7,ch8,failsafe,frame_lost`
- `airdata_can2.csv`: `time_s,dp1_pa,dp2_pa,dp3_pa,dp4_pa,tas_mps,aoa_deg`
- `surfaces_can2.csv`: `time_s,elev_deg,ail_deg,rud_deg,flap_deg,load_factor_g`
- `attitude.csv`: `time_s,roll_deg,pitch_deg,yaw_deg,alt_fused_m`
- `events.csv`: `time_s,event_code,event_name,arg`
