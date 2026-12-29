/*
 * das_protocol.h — Especificacao em C do protocolo binario (v1)
 * Referencia: docs/PROTOCOL_AND_LOG_FORMAT.md / software/das_core/protocol.py
 *
 * Nota: cabecalho de especificacao; ainda nao incluido nos modulos de bring-up.
 *
 * Frame (Little-Endian):
 *   [0xDA][0x52][version=1][msg_id][len_lo][len_hi][timestamp_ms (4B)][payload (N B)][crc16 (2B)]
 *   CRC-16/CCITT-FALSE (poly=0x1021, init=0xFFFF) sobre bytes [2 .. 9+N].
 */

#ifndef DAS_PROTOCOL_H_
#define DAS_PROTOCOL_H_

#include <stdint.h>
#include <stddef.h>

#define DAS_PROTO_SYNC1   0xDAU
#define DAS_PROTO_SYNC2   0x52U
#define DAS_PROTO_VERSION 0x01U

/* Identificadores de mensagens (Placa -> MicroSD / Telemetria Solo) */
enum das_msg_id {
	DAS_MSG_HEALTH        = 0x01,
	DAS_MSG_IMU           = 0x02,
	DAS_MSG_BARO_MAG      = 0x03,
	DAS_MSG_GNSS          = 0x04,
	DAS_MSG_VESC_CAN1     = 0x05,
	DAS_MSG_RC_SBUS       = 0x06,
	DAS_MSG_AIRDATA_CAN2  = 0x07,
	DAS_MSG_SURFACES_CAN2 = 0x08,
	DAS_MSG_ATTITUDE      = 0x09,
	DAS_MSG_EVENT         = 0x0A,

	/* Comandos (Solo -> Placa) e ACK */
	DAS_CMD_PING          = 0x80,
	DAS_CMD_CAL_ZERO      = 0x81,
	DAS_CMD_LOG_START     = 0x82,
	DAS_CMD_LOG_STOP      = 0x83,
	DAS_CMD_MARK_EVENT    = 0x84,
	DAS_MSG_CMD_ACK       = 0x8F,
};

enum das_sys_state {
	DAS_STATE_IDLE        = 0,
	DAS_STATE_CALIBRATING = 1,
	DAS_STATE_LOGGING     = 2,
	DAS_STATE_FAULT       = 3,
};

/* Bits de saude em das_msg_health_t.sensor_mask */
#define DAS_SENS_ICM42688  (1U << 0)
#define DAS_SENS_BMI088    (1U << 1)
#define DAS_SENS_MS5611    (1U << 2)
#define DAS_SENS_IST8310   (1U << 3)
#define DAS_SENS_ZED_F9P   (1U << 4)
#define DAS_SENS_MICROSD   (1U << 5)
#define DAS_SENS_CAN1_VESC (1U << 6)
#define DAS_SENS_CAN2_EXP  (1U << 7)
#define DAS_SENS_RC_SBUS   (1U << 8)

typedef struct __attribute__((packed)) {
	uint8_t  sync1;
	uint8_t  sync2;
	uint8_t  version;
	uint8_t  msg_id;
	uint16_t payload_len;
	uint32_t timestamp_ms;
} das_frame_hdr_t;

typedef struct __attribute__((packed)) {
	uint8_t  state;
	uint16_t sensor_mask;
	uint16_t fault_mask;
	uint16_t flight_id;
	uint16_t sd_free_mb;
	int16_t  cpu_temp_c10;
	uint16_t loop_hz;
	uint8_t  flags;
	uint16_t reserved;
} das_msg_health_t;

typedef struct __attribute__((packed)) {
	uint8_t  imu_id;      /* 0 = ICM-42688-P, 1 = BMI088 */
	uint8_t  reserved;
	int16_t  temp_c100;
	float    ax, ay, az;  /* m/s^2 */
	float    gx, gy, gz;  /* rad/s */
} das_msg_imu_t;

typedef struct __attribute__((packed)) {
	float press_pa;
	float temp_c;
	float alt_qfe_m;
	float mx_ut, my_ut, mz_ut;
} das_msg_baro_mag_t;

typedef struct __attribute__((packed)) {
	int32_t  lat_e7;
	int32_t  lon_e7;
	int32_t  alt_msl_mm;
	int32_t  vn_mms, ve_mms, vd_mms;
	uint32_t hacc_mm, vacc_mm;
	uint8_t  fix_type;
	uint8_t  carr_soln;   /* 0=No RTK, 1=Float, 2=Fixed */
	uint8_t  num_sv;
	uint8_t  flags;
} das_msg_gnss_t;

typedef struct __attribute__((packed)) {
	int32_t erpm;
	float   i_motor_a;
	float   i_batt_a;
	float   v_batt_v;
	float   duty;
	int16_t temp_fet_c10;
	int16_t temp_mot_c10;
} das_msg_vesc_t;

typedef struct __attribute__((packed)) {
	uint16_t ch[8];       /* 0..2047 (SBUS 11-bit) */
	uint8_t  flags;       /* bit0=failsafe, bit1=frame_lost */
	uint8_t  rssi;
	uint16_t reserved;
} das_msg_rc_sbus_t;

typedef struct __attribute__((packed)) {
	float dp_pa[4];       /* 4 sensores Pitot via CAN2 */
	float tas_mps;
	float aoa_deg;
} das_msg_airdata_t;

typedef struct __attribute__((packed)) {
	float elev_deg;
	float ail_deg;
	float rud_deg;
	float flap_deg;
	float load_factor_g;
} das_msg_surfaces_t;

typedef struct __attribute__((packed)) {
	float roll_deg;
	float pitch_deg;
	float yaw_deg;
	float alt_fused_m;
} das_msg_attitude_t;

typedef struct __attribute__((packed)) {
	uint16_t event_code;
	uint32_t arg;
	uint16_t reserved;
} das_msg_event_t;

typedef struct __attribute__((packed)) {
	uint32_t param;
} das_cmd_u32_t;

typedef struct __attribute__((packed)) {
	uint8_t  ack_msg_id;
	uint8_t  result;      /* 0 = OK */
	uint16_t reserved;
	uint32_t detail;
} das_msg_cmd_ack_t;

/* CRC-16/CCITT-FALSE (poly=0x1021, init=0xFFFF) */
static inline uint16_t das_crc16_ccitt(const uint8_t *data, size_t len)
{
	uint16_t crc = 0xFFFFU;
	for (size_t i = 0; i < len; i++) {
		crc ^= (uint16_t)data[i] << 8;
		for (int b = 0; b < 8; b++) {
			if (crc & 0x8000U) {
				crc = (uint16_t)((crc << 1) ^ 0x1021U);
			} else {
				crc <<= 1;
			}
		}
	}
	return crc;
}

#endif /* DAS_PROTOCOL_H_ */
