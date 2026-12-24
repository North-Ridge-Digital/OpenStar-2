/*
 * tsii_nic.cpp - the bus side of the TsiiNdis virtual NIC, tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * The card's offline decoder path forwards multicast IP (the data carousel) inside MPEG transport
 * packets (PACKET_OPCODE / PACKET_UPSTR_IP_PKT_CMD, ProcessPacketMsg); the bus driver rebuilds the
 * Ethernet frames and hands them to tsii_ndis.sys through fnWriteIpData. The "spigot" is turned on
 * (ONLINE_DECODER_OPCODE / ONLINE_DECODER_IP_INIT_CMD) when the miniport says it is ready.
 * NIC MAC address: 00:25:8E:00:00:63.
 */
#include "tsii_precomp.h"

/*
 * 0x19090 SendIgmpMCQuery
 * Hands the miniport a canned IGMPv2 general membership query (from 10.50.40.1 to 224.0.0.1, TTL 1,
 * max response 10 s) so the stack re-reports its multicast group memberships.
 */
UCHAR SendIgmpMCQuery(PVOID context)
{
    UCHAR rc;
    UCHAR igmpPacket[8];
    PUCHAR payloadPtr;
    UCHAR ethernet2Hdr[14];
    UCHAR ipHdr[20];
    IP_DATA_PACKET packet;

    payloadPtr = packet.payload;
    rc = FALSE;

    memset(packet.payload, 0, sizeof(packet.payload));

    /* dst 00:25:8E:00:00:63 (this NIC), src 00:16:47:77:73:7F, type IPv4 */
    ethernet2Hdr[0]  = 0x00;
    ethernet2Hdr[1]  = 0x25;
    ethernet2Hdr[2]  = 0x8E;
    ethernet2Hdr[3]  = 0x00;
    ethernet2Hdr[4]  = 0x00;
    ethernet2Hdr[5]  = 0x63;
    ethernet2Hdr[6]  = 0x00;
    ethernet2Hdr[7]  = 0x16;
    ethernet2Hdr[8]  = 0x47;
    ethernet2Hdr[9]  = 0x77;
    ethernet2Hdr[10] = 0x73;
    ethernet2Hdr[11] = 0x7F;
    ethernet2Hdr[12] = 0x08;
    ethernet2Hdr[13] = 0x00;
    memcpy(payloadPtr, ethernet2Hdr, sizeof(ethernet2Hdr));
    payloadPtr += sizeof(ethernet2Hdr);

    /* IPv4, TOS 0xC0, length 28, id 0x5C6A, TTL 1, proto IGMP, csum 0x4A82, 10.50.40.1 -> 224.0.0.1 */
    ipHdr[0]  = 0x45;
    ipHdr[1]  = 0xC0;
    ipHdr[2]  = 0x00;
    ipHdr[3]  = 0x1C;
    ipHdr[4]  = 0x5C;
    ipHdr[5]  = 0x6A;
    ipHdr[6]  = 0x00;
    ipHdr[7]  = 0x00;
    ipHdr[8]  = 0x01;
    ipHdr[9]  = 0x02;
    ipHdr[10] = 0x4A;
    ipHdr[11] = 0x82;
    ipHdr[12] = 0x0A;
    ipHdr[13] = 0x32;
    ipHdr[14] = 0x28;
    ipHdr[15] = 0x01;
    ipHdr[16] = 0xE0;
    ipHdr[17] = 0x00;
    ipHdr[18] = 0x00;
    ipHdr[19] = 0x01;
    memcpy(payloadPtr, ipHdr, sizeof(ipHdr));
    payloadPtr += sizeof(ipHdr);

    /* IGMP membership query, max resp 10 s, csum 0xEE9B, group 0.0.0.0 */
    igmpPacket[0] = 0x11;
    igmpPacket[1] = 0x64;
    igmpPacket[2] = 0xEE;
    igmpPacket[3] = 0x9B;
    igmpPacket[4] = 0x00;
    igmpPacket[5] = 0x00;
    igmpPacket[6] = 0x00;
    igmpPacket[7] = 0x00;
    memcpy(payloadPtr, igmpPacket, sizeof(igmpPacket));
    payloadPtr += sizeof(igmpPacket);

    packet.payloadCount = 60;   /* padded to the Ethernet minimum */

    rc = gPdx->fnWriteIpData(packet, context);

    DbgPrint("Sent IGMP MC Query msg\n");

    return rc;
}

/* 0x19240 TsiiNdisQueryNicConfiguration */
VOID TsiiNdisQueryNicConfiguration(PTSII_BUS_NIC_CONFIG cfg)
{
    DbgPrint("TsiiNdisQueryNicConfiguration()");

    cfg->macAddr[0] = 0x00;
    cfg->macAddr[1] = 0x25;
    cfg->macAddr[2] = 0x8E;
    cfg->macAddr[3] = 0x00;
    cfg->macAddr[4] = 0x00;
    cfg->macAddr[5] = 0x63;
}

/* 0x19290 SendOfflineDecoderIpInitCmd */
VOID SendOfflineDecoderIpInitCmd(VOID)
{
    TsiiOnlineDecoderIpInitMsg msg;

    msg.header.command      = ONLINE_DECODER_IP_INIT_CMD;
    msg.header.opcode       = ONLINE_DECODER_OPCODE;
    msg.header.msgSize      = sizeof(TsiiOnlineDecoderIpInitMsg);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    RingPpcDoorbell(gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG)));
}

/* 0x19310 SendOfflineDecoderIpShutdownCmd */
VOID SendOfflineDecoderIpShutdownCmd(VOID)
{
    TsiiOnlineDecoderIpShutdownMsg msg;

    msg.header.command      = ONLINE_DECODER_IP_SHUTDOWN_CMD;
    msg.header.opcode       = ONLINE_DECODER_OPCODE;
    msg.header.msgSize      = sizeof(TsiiOnlineDecoderIpShutdownMsg);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    RingPpcDoorbell(gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG)));
}

/* 0x19390 TsiiNdisMpDriverEnabled - TSII_BUS_NDIS_INTERFACE.mpDriverEnabled */
VOID TsiiNdisMpDriverEnabled(PVOID context)
{
    gPdx->ndisMpReady = TRUE;
    gPdx->mpAdapter = context;

    SendIgmpMCQuery(context);

    DbgPrint("Turning on Ip spiggot()\n");
    SendOfflineDecoderIpInitCmd();
}

/* 0x193E0 TsiiNdisMpDriverDisabled - TSII_BUS_NDIS_INTERFACE.mpDriverDisabled */
VOID TsiiNdisMpDriverDisabled(PVOID context)
{
    gPdx->ndisMpReady = FALSE;

    if (context != gPdx->mpAdapter)
        DbgPrint("Hmmm...The mpAdapter that's being disabled doesn't match the one that was previously enabled!!!\n");

    gPdx->mpAdapter = NULL;

    DbgPrint("Turning off Ip spiggot()\n");
    SendOfflineDecoderIpShutdownCmd();
}
