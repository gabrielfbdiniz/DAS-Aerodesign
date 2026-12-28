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
 * Declaracao do subcomando raiz "das" compartilhado por todos os modulos.
 * Cada arquivo em src/modules/ usa SHELL_SUBCMD_ADD((das), ...) ou registra
 * seus comandos no menu principal "das", mantendo cada subsistema independente!
 */
SHELL_SUBCMD_SET_EXTERN(das_root_cmds);

#endif /* DAS_COMMON_H_ */
