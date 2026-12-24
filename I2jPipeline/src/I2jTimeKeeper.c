/* I2jTimeKeeper.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jPipeline/I2jTimeKeeper.c
 *
 * PURPOSE: keep the appliance's "air time" (packed VITC, hh:mm:ss.ff at 29.97)
 * synchronized to the incoming transport stream.  A dedicated thread
 * (I2jTimeKeeper_TimerThread) samples the newest {PTS, VITC} pair recovered
 * from the video stream (H.264 SEI user data when I2JPipeline.h264 is set,
 * otherwise MPEG-2 user data), extrapolates which serial timecode the output
 * should show *now* (stream PTS + configured latency vs the pipeline GstClock),
 * and publishes {pts, vitc, serial} into the VizGst shared-memory timestamp
 * block (TwcVizGstShm->timestamp[0], guarded by TwcVizGstClient.shmMutex).
 *
 * Error discipline: if predicted and actual serial timecode disagree by <= 3
 * frames the new value is accepted immediately; small persistent errors are
 * accumulated and after 10 consecutive out-of-tolerance frames a "Resynch."
 * drops the prediction anchor (num_jumps++).  With self->sim_vitc set (or after
 * 1000 consecutive samples without stream VITC) the thread instead publishes
 * wall-clock VITC from VitcFromTod(), which is how the sim/test modes run.
 *
 * KEY STRUCTURES: I2jTimeKeeper (see include/I2jTimeKeeper.h), TwcPtsAndVitc,
 * TwcVizGstTimestamp[2] in TwcVizGstShm (timestamp[0]=published time,
 * timestamp[1].vitcSn at +68 used as a +1000-frame deadline hint).
 *
 * GStreamer hook-in: reads pipeline->curClock (GstClock, gst_clock_get_time)
 * and the SEI/user-data extractors; no elements of its own.
 *
 * TRACEABILITY: raw output decomp_raw/hd/I2jTimeKeeper.c; every function keeps its
 * IDA address.  Control flow of the timer loop is preserved exactly as
 * decompiled (goto-based; see comment above the loop).
 */

#include <windows.h>
#include <glib.h>
#include <gst/gst.h>
#include <string.h>
#include "I2jTimeKeeper.h"
#include "I2JPipeline.h"    /* I2JPipeline object (I2jPipeline/ -- external) */
#include "TwcH264Sei.h"     /* TwcH264Sei_GetPtsAndVitc (this group) */
#include "TwcVizGst.h"      /* TwcVizGstShm/Client (I2JR_libtsii/TwcShm -- external) */

/* TwcMpegUserData_GetPtsAndVitc lives in ../I2jGstLib/TwcMpegUserData.c
 * (external module, header TwcMpegUserData.h).  Forward decl per DWARF
 * prototype (types_prototypes.h:218). */
#include "TwcMpegUserData.h" /* TwcMpegUserData_GetPtsAndVitc (external) */

/* Frames per day at 30000/1001 fps (serial-timecode modulus). */
#define SERIAL_TC_PER_DAY 2589408
/* Packed-VITC byte extracts (0xHHMMSSTT: HIBYTE=hour, BYTE2=minute, BYTE1=
 * second, low byte = frame).  IDA's names kept; the MinGW HIBYTE (windef.h) is
 * a 16-bit variant, so redefine locally. */
#undef  HIBYTE
#define HIBYTE(x) ((unsigned)(((x) >> 24) & 0xFF))
#define BYTE2(x)  ((unsigned)(((x) >> 16) & 0xFF))
#define BYTE1(x)  ((unsigned)(((x) >>  8) & 0xFF))
/* ns per frame at 30 fps used for coarse PTS-error -> frame conversion (raw
 * constant 33366666); the anchor extrapolation uses 3/100100000 frames/ns
 * (= 30000/1001 fps). */
#define NS_PER_FRAME_30   33366666LL

/* Static remembered serial tc across fallback publishes (DWARF static
 * lastVitcSn_49088). */
static int lastVitcSn_49088 = -1;   /* .data 0x48dfa0 */

/* ===========================================================================
 * FUNCTION : I2jTimeKeeper_TimerThread
 * ADDRESS  : 0x0047a384 .. 0x0047a937   (IDA ea 0x47a384)
 * SOURCE   : ../I2jPipeline/I2jTimeKeeper.c:65
 * SUMMARY  : Timer thread body (never returns).  Tracks stream VITC/PTS and
 *            publishes corrected timestamps into the VizGst shared block every
 *            time the predicted serial timecode advances; falls back to
 *            wall-clock VITC per the rules in the file header.
 * NOTE     : the decompiled loop is `while (self->sim_vitc == 0) {...}` with a
 *            `goto` back *into* the body from the post-loop fallback path --
 *            i.e. an infinite 10 ms loop in which iterations with
 *            self->sim_vitc != 0 only run the fallback (VitcFromTod) path.
 *            Preserved verbatim (labels renamed for readability).
 * ========================================================================= */
DWORD WINAPI __declspec(noreturn) I2jTimeKeeper_TimerThread(LPVOID lpParam)
{
    I2jTimeKeeper *self = (I2jTimeKeeper *)lpParam;
    I2JPipeline   *pipeline = self->pipeline;
    TwcMpegUserData *mpegUserData = pipeline->mpegUserData;  /* +808 */
    GstClock      *clock;
    TwcShmMutex   *m;                 /* &pipeline->vizGstClient.shmMutex (+1540) */
    TwcPtsAndVitc  curPtsAndVitc[2];
    gboolean       got;
    GstClockTime   now = 0;
    gint64         targetNs;          /* clock+latency, clamped >= 0 */
    gint64         ptsErrNs;          /* targetNs - cur.pts */
    gint64         lastPubNs = -1;    /* targetNs at the last accepted publish */
    int            lastSerialAtPub = -1; /* serial predicted at that publish (v29) */
    int            lastSerial = -1;   /* last serial actually published/accepted */
    int            errSum = 0;        /* accumulated frame error since resync */
    unsigned       nErr = 0;          /* consecutive out-of-tolerance frames */
    int            serialNow;         /* predicted serial tc for "now" */
    guint32        vitcNow;           /* packed VITC for "now" */
    int            errFrames;         /* predicted - actual, frames, +-half day */
    TwcVizGstShm  *shm;

    TwcSys_RegisterThread("TimeKeeper", self->timerThreadID);
    clock = pipeline->curClock;                    /* +8084 */
    if (clock == NULL) {                           /* wait for the pipeline clock */
        do
            Sleep(100);
        while (pipeline->curClock == NULL);
        clock = pipeline->curClock;
    }
    m = (TwcShmMutex *)&pipeline->vizGstClient.shmMutex;

    while (self->sim_vitc == 0) {
        /* --- stream VITC/PTS tracking ------------------------------------ */
        if (pipeline->h264 != 0)                   /* +200 */
            got = TwcH264Sei_GetPtsAndVitc(pipeline->seiMgr, curPtsAndVitc); /* +812 */
        else
            got = TwcMpegUserData_GetPtsAndVitc(mpegUserData, curPtsAndVitc);
        now = gst_clock_get_time(clock);
        if (got == FALSE)
            goto lbl_sim_vitc;                     /* no stream VITC (yet) */

        targetNs = (gint64)self->latency + (gint64)now;
        if (targetNs < 0)
            targetNs = 0;
        ptsErrNs = targetNs - (gint64)curPtsAndVitc[0].pts;

        /* Predict the serial tc the output should show now: the stream's next
         * valid serial tc, shifted by the PTS error in 30fps frames. */
        serialNow = (int)(ptsErrNs / NS_PER_FRAME_30)
                  + vitcToNextValidSerialTc(curPtsAndVitc[0].vitc, 1);
        if (serialNow <= SERIAL_TC_PER_DAY - 1)
            serialNow = (serialNow < 0) ? serialNow + SERIAL_TC_PER_DAY : serialNow;
        else
            serialNow = serialNow % SERIAL_TC_PER_DAY;

        if (serialNow != lastSerial) {
            self->raw_vitc = curPtsAndVitc[0].vitc;
            vitcNow = serialTcToVitc(serialNow, 1);
            if (lastPubNs > 0) {
                /* Error vs the last publish, extrapolated at 29.97 fps and
                 * wrapped into +-half day. */
                errFrames = (int)(lastSerialAtPub + 3 * (targetNs - lastPubNs) / 100100000)
                            % SERIAL_TC_PER_DAY - serialNow;
                if (errFrames > 1294704) {
                    errFrames -= SERIAL_TC_PER_DAY;
                } else if (errFrames <= -1294705) {
                    errFrames += SERIAL_TC_PER_DAY;
                }
                self->last_error = errFrames;

                if ((self->trace_flags & 3) != 0) {
                    /* fractional-error diagnostics mode */
                    double errFrac = (double)(targetNs - lastPubNs) / 33366666.0
                                   + (double)lastSerialAtPub - (double)serialNow;
                    if ((self->trace_flags & 2) != 0)
                        g_printerr("TimeKeeper: Err=%6.3f, tDelta=%d\n",
                                   errFrac,
                                   (int)((ptsErrNs - (gint64)self->latency) / 1000000));
                    self->abs_last_error = (int)(errFrac * 10.0) + 50; /* [sic: +50 bias] */
                    if ((unsigned)(errFrames + 3) <= 6)
                        goto lbl_accept;
                } else {
                    self->abs_last_error = (errFrames >= 0) ? errFrames : -errFrames;
                    if ((unsigned)(errFrames + 3) <= 6)
                        goto lbl_accept;
                }

                /* Out of tolerance: accumulate; 6 => warn, 10 => resync. */
                ++nErr;
                errSum += errFrames;
                if (nErr <= 6
                    || (g_printerr("TimeKeeper: VITC err=%2d, consec=%2d, got=%02d:%02d:%02d.%02d,last=%02d:%02d:%02d.%02d\n",
                                   errFrames, (int)nErr,
                                   (int)HIBYTE(vitcNow), (int)BYTE2(vitcNow),
                                   (int)BYTE1(vitcNow), (int)(guint8)vitcNow,
                                   (int)HIBYTE(self->cur_vitc), (int)BYTE2(self->cur_vitc),
                                   (int)BYTE1(self->cur_vitc), (int)(guint8)self->cur_vitc),
                          nErr <= 9)) {
                    lastSerial = serialNow;
                } else {
                    int avgErr = errSum / (int)nErr;
                    g_printerr("TimeKeeper: Resynch.  avgErr=%d\n", avgErr);
                    if ((unsigned)(avgErr + 30) > 60) {
                        /* big jump: reset the downstream deadline hint too */
                        pipeline->vizGstClient.shm->timestamp[1].vitcSn = serialNow + 1000;
                    }
                    ++self->num_jumps;
                    lastPubNs = targetNs;
                    lastSerialAtPub = serialNow;
                    lastSerial = serialNow;
                    errSum = 0;
                    nErr = 0;
                }
            } else {
                /* First sample: anchor the prediction and publish the +1000
                 * frame deadline hint into timestamp[1].vitcSn (+68). */
                pipeline->vizGstClient.shm->timestamp[1].vitcSn = serialNow + 1000;
                lastPubNs = targetNs;
                lastSerialAtPub = serialNow;
                errSum = 0;
            }
        }
        goto lbl_sleep;

lbl_accept:
        /* In tolerance: publish {pts, vitc, serial} to the shared block. */
        TwcShmMutex_Lock(m, -1);
        shm = pipeline->vizGstClient.shm;
        shm->timestamp[0].pts    = targetNs;
        shm->timestamp[0].vitc   = vitcNow;
        shm->timestamp[0].vitcSn = serialNow;
        TwcShmMutex_Unlock(m);
        self->cur_vitc = vitcNow;
        lastSerial = serialNow;
        errSum = 0;
        nErr = 0;

lbl_sleep:
        Sleep(10);
    }

    /* self->sim_vitc != 0: simulated (wall-clock) VITC mode. */
    now = gst_clock_get_time(clock);

lbl_sim_vitc:
    ++self->num_sims;
    if (self->sim_vitc != 0 || self->num_sims > 1000) {
        guint32 todVitc = VitcFromTod();
        int serial = vitcToSerialTc(todVitc, 1);

        if (serial != lastVitcSn_49088) {
            gint64 tNs;
            lastVitcSn_49088 = serial;
            tNs = (gint64)self->latency + (gint64)now;
            TwcShmMutex_Lock(m, -1);
            shm = pipeline->vizGstClient.shm;
            if (tNs < 0)
                tNs = 0;
            shm->timestamp[0].pts    = tNs;
            shm->timestamp[0].vitc   = todVitc;
            shm->timestamp[0].vitcSn = serial;
            TwcShmMutex_Unlock(m);
            self->cur_vitc = todVitc;
        }
    }
    goto lbl_sleep;   /* back into the 10 ms pacing (loop guard re-checked) */
}

/* ===========================================================================
 * FUNCTION : I2jTimeKeeper_Init
 * ADDRESS  : 0x0047a938 .. 0x0047a950   (IDA ea 0x47a938)
 * SOURCE   : ../I2jPipeline/I2jTimeKeeper.c:26
 * SUMMARY  : Zero the struct and remember the owning pipeline.
 * ========================================================================= */
void I2jTimeKeeper_Init(I2jTimeKeeper *self, I2JPipeline *pipeline)
{
    memset(self, 0, sizeof(I2jTimeKeeper));
    self->pipeline = pipeline;
}

/* ===========================================================================
 * FUNCTION : I2jTimeKeeper_SetLatency
 * ADDRESS  : 0x0047a950 .. 0x0047a963   (IDA ea 0x47a950)
 * SOURCE   : ../I2jPipeline/I2jTimeKeeper.c:37
 * SUMMARY  : Set the pipeline latency (ns) added to the clock when publishing.
 * ========================================================================= */
void I2jTimeKeeper_SetLatency(I2jTimeKeeper *self, GstClockTimeDiff latency)
{
    self->latency = latency;
}

/* ===========================================================================
 * FUNCTION : I2jTimeKeeper_Start
 * ADDRESS  : 0x0047a964 .. 0x0047a9bd   (IDA ea 0x47a964)
 * SOURCE   : ../I2jPipeline/I2jTimeKeeper.c:45
 * SUMMARY  : Spawn the timer thread (records handle + tid in the struct).
 * ========================================================================= */
void I2jTimeKeeper_Start(I2jTimeKeeper *self)
{
    HANDLE hThread = CreateThread(NULL, 0, I2jTimeKeeper_TimerThread, self,
                                  0, &self->timerThreadID);

    self->timerThreadHandle = hThread;
    if (hThread == NULL)
        g_printerr("I2jTimeKeeper: Can't create timer thread\n");
}
