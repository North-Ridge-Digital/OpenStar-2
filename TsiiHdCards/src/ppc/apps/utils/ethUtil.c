/*
 * ethUtil.c - small ethtool/MII tool for eth0 of the PowerPC (EMAC, ibm_newemac).
 *
 *   ethUtil [-s] [-dp] [-dd] [-rn] [-wp r v] [-rp r] ...
 *     -s    NIC statistics (ETHTOOL_GDRVINFO n_stats, ETHTOOL_GSTRINGS ETH_SS_STATS,
 *           ETHTOOL_GSTATS): "     <name>: <value>" lines
 *     -dp   PHY registers 0x00..0x1F (SIOCGMIIREG, PHY id 0): "reg %02X=%04X"
 *     -dd   driver register dump (ETHTOOL_GREGS, length from GDRVINFO regdump_len),
 *           8 bytes per line
 *     -rn   restart autonegotiation (ETHTOOL_NWAY_RST)
 *     -wp   write PHY register r = v (hex; SIOCSMIIREG)
 *     -rp   read PHY register r (hex; SIOCGMIIREG)
 * Options are processed in order and can be repeated. Always prints "\nethUtil" first;
 * with no arguments the usage (exit 0). Unknown option: "Unrecognized command", exit -1;
 * -wp/-rp without enough arguments: "need args", exit -1; socket failure: exit 70.
 * The usage line writes "[wp] [rp]" without the dashes (sic).
 *
 * Reconstructed from /twc/utils/ethUtil (decoder and encoder copies byte-identical;
 * 13417 bytes, sha256 c79a30a88ade...). The original is C++ with a .symtab: the names
 * main and send_ioctl(int, ifreq *) are the original's. Compiled as C here.
 *
 * Device: an AF_INET datagram socket; ioctls SIOCETHTOOL (0x8946), SIOCGMIIREG (0x8948),
 * SIOCSMIIREG (0x8949) on interface "eth0".
 * Caller: /twc/ts_rec_recovery.sh ("ethUtil -rn"), run by ts_rec.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <linux/sockios.h>
#include <linux/ethtool.h>
#include <linux/mii.h>

#define ETHUTIL_EXIT_NOSOCK     70

/* ethUtil 0x1000073c: send_ioctl(int, ifreq *) */
int send_ioctl(int fd, struct ifreq *ifr)
{
    return ioctl(fd, SIOCETHTOOL, ifr);
}

/* ethUtil 0x10000768: main */
int main(int argc, char **argv)
{
    struct ifreq ifr = { { "eth0" } };
    struct mii_ioctl_data *mii = (struct mii_ioctl_data *)&ifr.ifr_data;
    struct ethtool_drvinfo drvinfo;
    struct ethtool_value edata;
    struct ethtool_gstrings *strings;
    struct ethtool_stats *stats;
    struct ethtool_regs *regs;
    unsigned int n_stats;
    unsigned int i;
    unsigned int reg, val;
    int fd;
    int arg;
    const char *err;

    puts("\nethUtil");
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
    {
        perror("Cannot get control socket");
        return ETHUTIL_EXIT_NOSOCK;
    }
    if (argc < 2)
    {
        puts("Usage: ethUtil [-s] [-dp] [-dd] [-rn] [wp] [rp]");
        puts("       -s    Display stats");
        puts("       -dp   Display phy regs");
        puts("       -dd   Display driver regs");
        puts("       -rn   Force phy renegotiate");
        puts("       -wp   <r><v> write phy reg.");
        puts("       -rp   <r>    read phy reg.");
        return 0;
    }

    for (arg = 1; arg < argc; )
    {
        const char *opt = argv[arg];

        if (strcmp(opt, "-s") == 0)
        {
            arg++;
            drvinfo.cmd = ETHTOOL_GDRVINFO;
            ifr.ifr_data = (char *)&drvinfo;
            if (send_ioctl(fd, &ifr) < 0)
                goto drvinfo_failed;
            n_stats = drvinfo.n_stats;
            if (n_stats < 1)
            {
                fprintf(stderr, "no stats available\n");
                continue;
            }
            strings = calloc(1, n_stats * ETH_GSTRING_LEN + sizeof(*strings));
            stats = calloc(1, n_stats * sizeof(uint64_t) + sizeof(*stats));
            if (strings == NULL || stats == NULL)
            {
                fprintf(stderr, "no memory available\n");
                continue;
            }
            strings->cmd = ETHTOOL_GSTRINGS;
            strings->string_set = ETH_SS_STATS;
            strings->len = n_stats;
            ifr.ifr_data = (char *)strings;
            if (send_ioctl(fd, &ifr) < 0)
            {
                err = "Cannot get stats strings information";
                goto stats_failed;
            }
            stats->cmd = ETHTOOL_GSTATS;
            stats->n_stats = n_stats;
            ifr.ifr_data = (char *)stats;
            if (send_ioctl(fd, &ifr) < 0)
            {
                err = "Cannot get stats information";
stats_failed:
                perror(err);
                free(strings);
                free(stats);
                continue;
            }
            fprintf(stdout, "NIC statistics:\n");
            for (i = 0; i < n_stats; i++)
                fprintf(stdout, "     %.*s: %llu\n", ETH_GSTRING_LEN,
                        &strings->data[i * ETH_GSTRING_LEN], (unsigned long long)stats->data[i]);
            fputc('\n', stdout);
            free(strings);
            free(stats);
        }
        else if (strcmp(opt, "-dp") == 0)
        {
            arg++;
            for (reg = 0; reg < 32; reg++)
            {
                mii->phy_id = 0;
                mii->reg_num = reg;
                mii->val_in = 0;
                mii->val_out = 0;
                if (ioctl(fd, SIOCGMIIREG, &ifr) != 0)
                    goto phy_read_failed;
                printf("reg %02X=%04X\n", reg, mii->val_out);
            }
        }
        else if (strcmp(opt, "-dd") == 0)
        {
            arg++;
            drvinfo.cmd = ETHTOOL_GDRVINFO;
            ifr.ifr_data = (char *)&drvinfo;
            if (send_ioctl(fd, &ifr) < 0)
            {
drvinfo_failed:
                perror("Cannot get driver information");
                continue;
            }
            regs = calloc(1, drvinfo.regdump_len + sizeof(*regs));
            if (regs == NULL)
            {
                perror("Cannot allocate memory for register dump");
                continue;
            }
            regs->cmd = ETHTOOL_GREGS;
            regs->len = drvinfo.regdump_len;
            ifr.ifr_data = (char *)regs;
            if (send_ioctl(fd, &ifr) < 0)
            {
                perror("Cannot get register dump");
                free(regs);
                continue;
            }
            fprintf(stdout, "\rRegisters:\nOffset\tValues\n");
            fprintf(stdout, "--------\t-----");
            for (i = 0; i < regs->len; )
            {
                fprintf(stdout, "\n%03X:\t", i);
                do
                    fprintf(stdout, " %02x", regs->data[i++]);
                while (i < regs->len && (i & 7) != 0);
            }
            fprintf(stdout, "\n\n");
            free(regs);
        }
        else if (strcmp(opt, "-rn") == 0)
        {
            arg++;
            edata.cmd = ETHTOOL_NWAY_RST;
            ifr.ifr_data = (char *)&edata;
            if (send_ioctl(fd, &ifr) < 0)
                perror("Cannot restart autonegotiation");
        }
        else if (strcmp(opt, "-wp") == 0)
        {
            if (argc - (arg + 1) < 2)
                goto need_args;
            sscanf(argv[arg + 1], "%X", &reg);
            sscanf(argv[arg + 2], "%X", &val);
            arg += 3;
            mii->phy_id = 0;
            mii->reg_num = reg;
            mii->val_in = val;
            mii->val_out = 0;
            if (ioctl(fd, SIOCSMIIREG, &ifr) != 0)
                perror("Cannot set phy reg");
            else
                printf("reg %02X=%04X\n", reg, mii->val_in);
        }
        else if (strcmp(opt, "-rp") == 0)
        {
            if (argc - (arg + 1) < 1)
                goto need_args;
            sscanf(argv[arg + 1], "%X", &val);
            arg += 2;
            reg = val;
            mii->phy_id = 0;
            mii->reg_num = reg;
            mii->val_in = 0;
            mii->val_out = 0;
            if (ioctl(fd, SIOCGMIIREG, &ifr) != 0)
            {
phy_read_failed:
                perror("Cannot get phy reg");
                continue;
            }
            printf("reg %02X=%04X\n", reg, mii->val_out);
        }
        else
        {
            puts("Unrecognized command");
            return -1;
        }
    }
    return 0;

need_args:
    puts("need args");
    return -1;
}
