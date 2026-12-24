#!/usr/bin/env python3
"""Symbol diff of the cards' kernel against vanilla 2.6.23.

    usage: python tools/kernel/symdiff.py <syms.tsv> <linux-2.6.23.tar.xz> [-o out.tsv]

syms.tsv is the output of tools/kernel/kallsyms.py (the image has text symbols only;
CONFIG_KALLSYMS_ALL is off). A symbol is "new" when its name occurs nowhere in the vanilla
tree as an identifier (any .c/.h/.S/.s/.lds file). New symbols are classified with the
rules below, each of which says where the name comes from; a name no rule covers is
reported as "unclassified".

Classes:
  vanilla-macro  built by a macro that exists in vanilla 2.6.23 (token pasting), so the
                 name is new but the code is upstream (or the DENX variant of the macro)
  vendor         DENX/AMCC code in the linux-2.6-denx tree the kernel was built from
  board          the Dash31 board port and its drivers (3D Crew)
"""
import argparse, collections, re, sys, tarfile

RULES = [
    # (class, regex, origin)
    ('vanilla-macro', r'show_(pm|irq|paddr|index|vendor)$',
     'arch/ppc/syslib/ocp.c OCP_DEF_ATTR (sysfs of OCP devices)'),
    ('vanilla-macro', r'ppc4xx_uic[0-3]_(enable|disable|ack|end)$',
     'arch/ppc/syslib/ppc4xx_pic.c UIC_HANDLERS(n), one set per UIC'),
    ('vanilla-macro', r'(modinfo_\w+_exists|free_modinfo_\w+|show_modinfo_\w+|setup_modinfo_\w+)$',
     'kernel/module.c MODINFO_ATTR(version/srcversion)'),
    ('vanilla-macro', r'fops_u(8|16|32|64)_open$',
     'fs/debugfs/file.c DEFINE_SIMPLE_ATTRIBUTE(fops_uN, ...)'),
    ('vanilla-macro', r'(irq|class|subsystem_device|subsystem_vendor|device|vendor)_show$',
     'drivers/pci/pci-sysfs.c pci_config_attr()'),
    ('vanilla-macro', r'format_\w+$', 'net/core/net-sysfs.c NETDEVICE_SHOW()'),
    ('vanilla-macro', r'show_(tx|rx)_\w+$|show_(collisions|multicast)$',
     'net/core/net-sysfs.c NETSTAT_ENTRY()'),
    ('vendor', r'show_emac_(tx|rx)coal_irq$',
     'DENX include/asm-ppc/ibm_ocp.h: EMAC coalescing IRQ attributes (not in 2.6.23)'),
    ('vanilla-macro', r'show_(iic|mal|emac)_\w+$',
     'include/asm-ppc/ibm_ocp.h OCP_SYSFS_ADDTL() in ppc440spe.c'),
    ('vendor', r'invalidate_l2cache_range$',
     'DENX: 440SPe L2 cache invalidate by range via DCRs 0x31/0x32/0x34 (source file INFERRED)'),
    ('vendor', r'(is_end_point|pcie_dmer_(en|dis)able|pcie_get_base|pcie_validate_bdf|'
               r'ppc4xx_setup_pcie|ppc4xx_init_pcie_root_or_endport)$',
     'DENX arch/ppc/syslib 4xx PCIe layer (ppc4xx_pcie)'),
    ('vendor', r'(dp83865_init|genmii_init|m88e1111_init|et1011c_init|ns_exp_(read|write))$',
     'DENX drivers/net/ibm_emac/ibm_emac_phy.c PHY table'),
    ('vendor', r'ppc440spe_register_raid_devices$',
     'DENX arch/ppc/platforms/4xx/ppc440spe.c: ADMA/I2O RAID device setup'),
    ('vendor', r'_*ppc440spe_\w+$', 'AMCC drivers/dma/ppc440spe-adma.c (async_tx RAID engine)'),
    ('board', r'dash31_\w+$|init_dash31$', 'arch/ppc/platforms/4xx/dash31.c, drivers/mtd/maps/dash31.c'),
    ('board', r'(thunderstorm|nielsen)_spigpio_\w+$',
     'drivers/spi/spi_thunderstorm.c, drivers/spi/spi_nielsen.c'),
]


def vanilla_idents(tarball):
    rx = re.compile(rb'[A-Za-z_][A-Za-z0-9_]*')
    ids = set()
    with tarfile.open(tarball) as t:
        for m in t:
            if m.isfile() and m.name.endswith(('.c', '.h', '.S', '.s', '.lds')):
                ids.update(rx.findall(t.extractfile(m).read()))
    return {i.decode() for i in ids}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('syms')
    ap.add_argument('tarball')
    ap.add_argument('-o', '--out')
    a = ap.parse_args()
    van = vanilla_idents(a.tarball)
    rows = [l.rstrip('\n').split('\t') for l in open(a.syms)][1:]
    out = []
    for addr, typ, name, size, _ in rows:
        if name in van:
            continue
        for cls, rx, origin in RULES:
            if re.match(rx, name):
                break
        else:
            cls, origin = 'unclassified', ''
        out.append((addr, typ, name, size, cls, origin))
    print('%d symbols, %d not in vanilla 2.6.23' % (len(rows), len(out)))
    for cls, n in collections.Counter(r[4] for r in out).most_common():
        print('  %-14s %d' % (cls, n))
    by = collections.Counter((r[4], r[5]) for r in out)
    for (cls, origin), n in sorted(by.items()):
        print('    %-14s %3d  %s' % (cls, n, origin))
    if a.out:
        with open(a.out, 'w', newline='\n') as f:
            f.write('addr\ttype\tname\tsize\tclass\torigin\n')
            for r in out:
                f.write('\t'.join(r) + '\n')


if __name__ == '__main__':
    main()
