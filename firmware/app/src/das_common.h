#ifndef DAS_COMMON_H_
#define DAS_COMMON_H_

#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>

/*
 * Versao do firmware base modular de bring-up e diagnostico.
 * Incrementar conforme novos drivers/modos (EKF, logging de voo) forem adicionados.
 */
#define DAS_FW_VERSION "0.1.0-bringup"

/*
 * Cada arquivo em src/modules/ usa SHELL_SUBCMD_ADD((das), ...) para registrar
 * automaticamente seus comandos na secao de linker do menu raiz "das" criado
 * em main.c (sem precisar declarar extern!).
 */

#endif /* DAS_COMMON_H_ */
