/*
 * Modulo 02 — Dual IMU em SPI2 (U301 ICM-42688-P + U302 BMI088)
 *
 * NOTA DE APRENDIZADO (ZEPHYR):
 * Repare que NAO escrevemos nenhum registrador SPI manualmente aqui!
 * Os drivers oficiais do Zephyr (icm42688 e bmi08x) cuidam da inicializacao
 * (incluindo o pulso dummy de CSB1 do BMI088 Accel) e entregam os dados ja
 * convertidos em unidades SI (m/s^2 e rad/s) pela API padrao sensor_*.
 *
 * Comandos no Shell:
 *   das imu status       -> Verifica se U301 e U302 responderam no SPI2
 *   das imu read         -> Le 1 amostra de ambas as IMUs + modulo |g|
 *   das imu stream <n>   -> Imprime <n> amostras a 10 Hz (padrao 20)
 */

#include <math.h>
#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/shell/shell.h>

#include "das_common.h"

static const struct device *const dev_icm = DEVICE_DT_GET_OR_NULL(DT_ALIAS(imu_primary));
static const struct device *const dev_bmi_acc = DEVICE_DT_GET_OR_NULL(DT_ALIAS(imu_accel));
static const struct device *const dev_bmi_gyr = DEVICE_DT_GET_OR_NULL(DT_ALIAS(imu_gyro));

static void print_imu_sample(const struct shell *sh)
{
	struct sensor_value acc[3], gyr[3];

	/* 1. U301 — TDK ICM-42688-P */
	if (dev_icm && device_is_ready(dev_icm)) {
		if (sensor_sample_fetch(dev_icm) == 0) {
			sensor_channel_get(dev_icm, SENSOR_CHAN_ACCEL_XYZ, acc);
			sensor_channel_get(dev_icm, SENSOR_CHAN_GYRO_XYZ, gyr);
			double ax = sensor_value_to_double(&acc[0]);
			double ay = sensor_value_to_double(&acc[1]);
			double az = sensor_value_to_double(&acc[2]);
			double g_norm = sqrt(ax * ax + ay * ay + az * az) / 9.80665;
			shell_print(sh,
				"ICM42688 | A[m/s2]: %6.2f %6.2f %6.2f (|g|=%.2f) | G[rad/s]: %6.3f %6.3f %6.3f",
				ax, ay, az, g_norm,
				sensor_value_to_double(&gyr[0]),
				sensor_value_to_double(&gyr[1]),
				sensor_value_to_double(&gyr[2]));
		} else {
			shell_warn(sh, "ICM42688: falha na leitura SPI2");
		}
	} else {
		shell_warn(sh, "ICM42688 (U301): nao detectada / nao pronta");
	}

	/* 2. U302 — Bosch BMI088 (Accel + Gyro independentes) */
	if (dev_bmi_acc && device_is_ready(dev_bmi_acc) &&
	    dev_bmi_gyr && device_is_ready(dev_bmi_gyr)) {
		if (sensor_sample_fetch(dev_bmi_acc) == 0 &&
		    sensor_sample_fetch(dev_bmi_gyr) == 0) {
			sensor_channel_get(dev_bmi_acc, SENSOR_CHAN_ACCEL_XYZ, acc);
			sensor_channel_get(dev_bmi_gyr, SENSOR_CHAN_GYRO_XYZ, gyr);
			double ax = sensor_value_to_double(&acc[0]);
			double ay = sensor_value_to_double(&acc[1]);
			double az = sensor_value_to_double(&acc[2]);
			double g_norm = sqrt(ax * ax + ay * ay + az * az) / 9.80665;
			shell_print(sh,
				"BMI088   | A[m/s2]: %6.2f %6.2f %6.2f (|g|=%.2f) | G[rad/s]: %6.3f %6.3f %6.3f",
				ax, ay, az, g_norm,
				sensor_value_to_double(&gyr[0]),
				sensor_value_to_double(&gyr[1]),
				sensor_value_to_double(&gyr[2]));
		} else {
			shell_warn(sh, "BMI088: falha na leitura SPI2");
		}
	} else {
		shell_warn(sh, "BMI088 (U302): nao detectada / nao pronta");
	}
}

static int cmd_imu_status(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "U301 ICM-42688-P (PB12 CS) : %s",
		    (dev_icm && device_is_ready(dev_icm)) ? "OK" : "FALHA");
	shell_print(sh, "U302 BMI088 Accel (PC6 CS) : %s",
		    (dev_bmi_acc && device_is_ready(dev_bmi_acc)) ? "OK" : "FALHA");
	shell_print(sh, "U302 BMI088 Gyro  (PC7 CS) : %s",
		    (dev_bmi_gyr && device_is_ready(dev_bmi_gyr)) ? "OK" : "FALHA");
	return 0;
}

static int cmd_imu_read(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);
	print_imu_sample(sh);
	return 0;
}

static int cmd_imu_stream(const struct shell *sh, size_t argc, char **argv)
{
	int count = (argc > 1) ? atoi(argv[1]) : 20;
	if (count < 1 || count > 200) {
		shell_error(sh, "Informe entre 1 e 200 amostras.");
		return -EINVAL;
	}

	for (int i = 0; i < count; i++) {
		print_imu_sample(sh);
		k_msleep(100);
	}
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(imu_subcmds,
	SHELL_CMD(status, NULL, "Verifica status das IMUs U301 e U302 no SPI2", cmd_imu_status),
	SHELL_CMD(read, NULL, "Le uma amostra de ambas as IMUs", cmd_imu_read),
	SHELL_CMD_ARG(stream, NULL, "stream [n=20] - exibe amostras a 10 Hz", cmd_imu_stream, 1, 1),
	SHELL_SUBCMD_SET_END
);

SHELL_SUBCMD_ADD((das), imu, &imu_subcmds, "Testes da Dual IMU (ICM-42688-P + BMI088)", NULL, 1, 0);
