/*
 * twclib_map.h - the TWC C library linked into tsii.x (0x10032388..0x1003f824, compiled
 * with optimisation), mapped onto the function list of the same library in the DWARF build
 * of TWCDM6467Server (decomp_native/davinci/dwarf/dec_TWCDM6467Server/functions.json):
 * same unit order (TWCHostDM6467, TWCTrace, TWCFifo, TWCMemory, TWCMutex, TWCCond,
 * TWCMemAllocator, TWCSem, TWCTime, TWCStdIo, TWCStdIoMaster, TWCFifoMaster), same
 * function order inside each unit, string literals confirm the anchors. The '.' entries
 * fill DWARF gaps of exactly the same size (static functions the DWARF list omits).
 * Not reconstructed here: the library sources belong to src/ppc/apps/davinci (paths
 * below are relative to it). This file holds only the address map ([ext] entries).
 *
 * 0x10032388 [ext] TWCHostDM6467 (static, unnamed in the DWARF function list) -- TWCHost/TWCHostDM6467.c
 * 0x100323e0 [ext] TWCHostDM6467 (static, unnamed in the DWARF function list) -- TWCHost/TWCHostDM6467.c
 * 0x10032420 [ext] TWCHostDM6467Destroy -- TWCHost/TWCHostDM6467.c
 * 0x10032524 [ext] TWCHostDM6467SetDefaults -- TWCHost/TWCHostDM6467.c
 * 0x10032580 [ext] TWCHostDM6467Create -- TWCHost/TWCHostDM6467.c
 * 0x10033728 [ext] TWCTraceCreate -- common/TWCTrace.c
 * 0x10033a50 [ext] TWCTraceDestroy -- common/TWCTrace.c
 * 0x10033c40 [ext] TWCTraceSetDefaults -- common/TWCTrace.c
 * 0x10033ca8 [ext] TWCTraceStart -- common/TWCTrace.c
 * 0x10034100 [ext] TWCTraceAttachModule -- common/TWCTrace.c
 * 0x100341ec [ext] TWCTraceDetachModule -- common/TWCTrace.c
 * 0x10034288 [ext] TWCTracePrintf -- common/TWCTrace.c
 * 0x100344ec [ext] TWCTraceDumpHex -- common/TWCTrace.c
 * 0x10034630 [ext] _TWCTraceThread -- common/TWCTrace.c
 * 0x10035460 [ext] _TWCTraceDoCommand -- common/TWCTrace.c
 * 0x10035c68 [ext] _TWCTraceBrokenPipeAction -- common/TWCTrace.c
 * 0x10035ce0 [ext] _TWCTraceWrite -- common/TWCTrace.c
 * 0x10036144 [ext] _FindModuleByName -- common/TWCTrace.c
 * 0x100361d8 [ext] _FindModuleByPtr -- common/TWCTrace.c
 * 0x10036234 [ext] _RemoveModule -- common/TWCTrace.c
 * 0x100363a0 [ext] _InsertModule -- common/TWCTrace.c
 * 0x100368d4 [ext] _ShuffleGuardValues -- common/TWCFifo.c
 * 0x10036980 [ext] TWCFifo (static, unnamed in the DWARF function list) -- common/TWCFifo.c
 * 0x100369c0 [ext] TWCFifo (static, unnamed in the DWARF function list) -- common/TWCFifo.c
 * 0x10036a18 [ext] TWCDumpMem -- common/TWCFifo.c
 * 0x10036aec [ext] TWCFifoCreate -- common/TWCFifo.c
 * 0x10036fb8 [ext] TWCFifoProducerDestroy -- common/TWCFifo.c
 * 0x1003703c [ext] TWCFifoConsumerDestroy -- common/TWCFifo.c
 * 0x100370c0 [ext] TWCFifoDestroy -- common/TWCFifo.c
 * 0x10037238 [ext] TWCFifoSetDefaults -- common/TWCFifo.c
 * 0x10037298 [ext] TWCFifoSetPutCallback -- common/TWCFifo.c
 * 0x100372e0 [ext] TWCFifoSetFreeCallback -- common/TWCFifo.c
 * 0x10037328 [ext] _TWCFifoDump -- common/TWCFifo.c
 * 0x1003782c [ext] _TWCFifoConsumerDump -- common/TWCFifo.c
 * 0x10037d60 [ext] _TWCFifoProducerDump -- common/TWCFifo.c
 * 0x10038294 [ext] _TWCFifoRemain -- common/TWCFifo.c
 * 0x10038360 [ext] _TWCFifoProducerRemain -- common/TWCFifo.c
 * 0x100384a0 [ext] _TWCFifoAlloc -- common/TWCFifo.c
 * 0x1003895c [ext] _TWCFifoProducerAlloc -- common/TWCFifo.c
 * 0x10038ef0 [ext] _TWCFifoPut -- common/TWCFifo.c
 * 0x10039454 [ext] _TWCFifoProducerPut -- common/TWCFifo.c
 * 0x100399dc [ext] _TWCFifoGet -- common/TWCFifo.c
 * 0x10039d64 [ext] _TWCFifoConsumerGet -- common/TWCFifo.c
 * 0x1003a1bc [ext] _TWCFifoAvail -- common/TWCFifo.c
 * 0x1003a288 [ext] _TWCFifoQueued -- common/TWCFifo.c
 * 0x1003a36c [ext] _TWCFifoConsumerAvail -- common/TWCFifo.c
 * 0x1003a4ac [ext] _TWCFifoFree -- common/TWCFifo.c
 * 0x1003a8a0 [ext] _TWCFifoConsumerFree -- common/TWCFifo.c
 * 0x1003ad60 [ext] TWCFifoProducerSetDefaults -- common/TWCFifo.c
 * 0x1003adb0 [ext] TWCFifoConsumerSetDefaults -- common/TWCFifo.c
 * 0x1003ae00 [ext] TWCFifoProducerCreate -- common/TWCFifo.c
 * 0x1003b5c8 [ext] TWCFifoConsumerCreate -- common/TWCFifo.c
 * 0x1003bd90 [ext] _TWCFifoErrFxn -- common/TWCFifo.c
 * 0x1003bdb4 [ext] TWCMemoryInit -- common/TWCMemory.c
 * 0x1003be28 [ext] TWCMemoryDump -- common/TWCMemory.c
 * 0x1003c020 [ext] TWCMemoryCheck -- common/TWCMemory.c
 * 0x1003c09c [ext] TWCMemoryDestroy -- common/TWCMemory.c
 * 0x1003c0f0 [ext] TWCMalloc -- common/TWCMemory.c
 * 0x1003c400 [ext] TWCSegMalloc -- common/TWCMemory.c
 * 0x1003c464 [ext] TWCSegFree -- common/TWCMemory.c
 * 0x1003c4b0 [ext] TWCFree -- common/TWCMemory.c
 * 0x1003c628 [ext] _TWCMemoryFindEntry -- common/TWCMemory.c
 * 0x1003c68c [ext] _TWCMemoryCheckBuffer -- common/TWCMemory.c
 * 0x1003c81c [ext] TWCMutexCreate -- common/TWCMutex.c
 * 0x1003c8a4 [ext] TWCMutexLock -- common/TWCMutex.c
 * 0x1003c8f0 [ext] TWCMutexTryLock -- common/TWCMutex.c
 * 0x1003c93c [ext] TWCMutexUnlock -- common/TWCMutex.c
 * 0x1003c980 [ext] TWCMutexDestroy -- common/TWCMutex.c
 * 0x1003c9cc [ext] TWCCondCreate -- common/TWCCond.c
 * 0x1003ca54 [ext] TWCCondSignal -- common/TWCCond.c
 * 0x1003ca98 [ext] TWCCondWait -- common/TWCCond.c
 * 0x1003cbfc [ext] TWCCondDestroy -- common/TWCCond.c
 * 0x1003cc50 [ext] TWCMemAllocStdCreate -- common/TWCMemAllocator.c
 * 0x1003cdac [ext] TWCMemAllocStdDestroy -- common/TWCMemAllocator.c
 * 0x1003ce10 [ext] _TWCMemAllocStd_Alloc -- common/TWCMemAllocator.c
 * 0x1003cf24 [ext] _TWCMemAllocStd_Free -- common/TWCMemAllocator.c
 * 0x1003cf48 [ext] _TWCMemAllocStd_AddrToOff -- common/TWCMemAllocator.c
 * 0x1003cfbc [ext] _TWCMemAllocStd_OffToAddr -- common/TWCMemAllocator.c
 * 0x1003d024 [ext] TWCSemCreate -- common/TWCSem.c
 * 0x1003d1e8 [ext] TWCSemPost -- common/TWCSem.c
 * 0x1003d234 [ext] TWCSemPend -- common/TWCSem.c
 * 0x1003d3f8 [ext] TWCSemDestroy -- common/TWCSem.c
 * 0x1003d4a0 [ext] TWCTimeInit -- common/TWCTime.c
 * 0x1003d4bc [ext] TWCSleep -- common/TWCTime.c
 * 0x1003d560 [ext] TWCTicks -- common/TWCTime.c
 * 0x1003d634 [ext] TWCStdIoGetStd -- common/TWCStdIo.c
 * 0x1003d6dc [ext] TWCStdIoSetStd -- common/TWCStdIo.c
 * 0x1003d72c [ext] _TWCStdIo_Open -- common/TWCStdIo.c
 * 0x1003d908 [ext] _TWCStdIo_Close -- common/TWCStdIo.c
 * 0x1003da08 [ext] _TWCStdIo_Read -- common/TWCStdIo.c
 * 0x1003dae8 [ext] _TWCStdIo_Write -- common/TWCStdIo.c
 * 0x1003dbc8 [ext] _TWCStdIo_Seek -- common/TWCStdIo.c
 * 0x1003dd1c [ext] TWCStdIoMasterCreate -- common/TWCStdIoMaster.c
 * 0x1003e050 [ext] TWCStdIoMasterSetDefaults -- common/TWCStdIoMaster.c
 * 0x1003e0c8 [ext] TWCStdIoMasterDestroy -- common/TWCStdIoMaster.c
 * 0x1003e178 [ext] _TWCStdIoMasterService -- common/TWCStdIoMaster.c
 * 0x1003e83c [ext] TWCFifoMaster (static, unnamed in the DWARF function list; between TWCStdIoMaster.c and TWCFifoMaster.c) -- common/TWCFifoMaster.c
 * 0x1003e8d8 [ext] TWCFifoMaster (static, unnamed in the DWARF function list) -- common/TWCFifoMaster.c
 * 0x1003e918 [ext] TWCFifoMaster (static, unnamed in the DWARF function list) -- common/TWCFifoMaster.c
 * 0x1003e970 [ext] TWCFifoMasterCreate -- common/TWCFifoMaster.c
 * 0x1003eda8 [ext] TWCFifoMaster (static, unnamed in the DWARF function list) -- common/TWCFifoMaster.c
 * 0x1003ede8 [ext] TWCFifoMaster (static, unnamed in the DWARF function list) -- common/TWCFifoMaster.c
 * 0x1003ee40 [ext] TWCFifoMasterGetOffset -- common/TWCFifoMaster.c
 * 0x1003eea4 [ext] TWCFifoMasterDestroy -- common/TWCFifoMaster.c
 * 0x1003ef34 [ext] _TWCFifoMasterNewProd -- common/TWCFifoMaster.c
 * 0x1003f1b0 [ext] _TWCFifoMasterNewCons -- common/TWCFifoMaster.c
 * 0x1003f42c [ext] _TWCFifoServiceMain -- common/TWCFifoMaster.c
 * 0x1003f7a4 [ext] TWCFifoMasterSetDefaults -- common/TWCFifoMaster.c
 * 0x1003f7fc [ext] TWCFifoMasterGetManager -- common/TWCFifoMaster.c
 */
