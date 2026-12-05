/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Embed the preinit runner. It is only needed until kernmon_preinit_init() copies
 * it into shmem, so keep it in an init section that is freed after load.
 */
	.section .init.rodata, "a"
	.balign 16
	.global kernmon_preinit_runner_start
kernmon_preinit_runner_start:
	.incbin KERNMON_PREINIT_RUNNER_BIN
	.global kernmon_preinit_runner_end
kernmon_preinit_runner_end:
