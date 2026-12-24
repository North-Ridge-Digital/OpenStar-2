/*
 * tsii_configuration.h - persistent configuration (key/value pairs kept by the card's PPC in the
 * PERSISTENT CONFIG flash region) and the health report request, tsii_bus.sys 1.0.9 (The 3D Crew).
 * The IOCTLs are parked on configQueue and served by a system thread (SpawnConfigJob ->
 * ConfigThreadProc), which sends CONFIG_OPCODE messages to the card.
 */
#ifndef _TSII_CONFIGURATION_H_
#define _TSII_CONFIGURATION_H_

/* PDB: enum ConfigOps */
typedef enum ConfigOps
{
    CFGADD      = 0,
    CFGREMOVE   = 1,
    CFGUPDATE   = 2,
    CFGINIT     = 3,
    CFGINFO     = 4,
    CFGDONE     = 5,
    HEALTHINFO  = 6,
} ConfigOps;

extern "C" {
NTSTATUS SpawnConfigJob(ConfigOps op);
VOID AddConfiguration(PKeyValueParams kv);
VOID RemoveConfiguration(PKeyValueParams kv);
VOID UpdateConfiguration(PKeyValueParams kv);
VOID InitConfiguration(PKeyValueParams kv);
VOID CompleteConfiguration(VOID);
VOID ConfigThreadProc(PVOID pContext);
VOID SignalHealthEvent(VOID);
}

#endif /* _TSII_CONFIGURATION_H_ */
