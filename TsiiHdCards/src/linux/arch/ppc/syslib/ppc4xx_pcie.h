/*
 * 4xx PCI Express layer used by the Dash31 board (DENX/AMCC vendor code, not
 * reconstructed: identified only, see docs/kernel-dash31.md).
 *
 * INFERRED: the cards' kernel replaces 2.6.23's arch/ppc/syslib/ppc440spe_pcie.c
 * (ppc440spe_init_pcie_rootport, ppc440spe_setup_pcie) with a 4xx PCIe layer whose
 * kallsyms names are listed below. This header only declares the two entry points
 * dash31.c calls, with the argument use seen at the call sites in
 * 0xc02c7c40 dash31_setup_arch. File name and location are INFERRED.
 *
 *   0xc000c830 is_end_point            0xc000c9c4 pcie_write_config
 *   0xc000c890 pcie_dmer_disable       0xc000ca84 ppc4xx_setup_pcie
 *   0xc000c8b8 pcie_dmer_enable        0xc000cd84 ppc4xx_init_pcie_root_or_endport
 *   0xc000c8e0 pcie_get_base           0xc000d100 pcie_read_config
 *   0xc000c900 pcie_validate_bdf
 */
#ifndef __PPC_SYSLIB_PPC4XX_PCIE_H
#define __PPC_SYSLIB_PPC4XX_PCIE_H

#include <linux/pci.h>

/* 0xc000cd84: r3 = port (1 or 2); 0 on success */
extern int ppc4xx_init_pcie_root_or_endport(int port);

/* 0xc000ca84: r3 = hose, r4 = port; 0 on success */
extern int ppc4xx_setup_pcie(struct pci_controller *hose, int port);

#endif /* __PPC_SYSLIB_PPC4XX_PCIE_H */
