/* SimViz.c
 * ============================================================================
 * Simulated Viz/Gfx frame generator (I2jPipeline).
 *
 * Purpose in the pipeline: "SimViz" -- a test/simulation stand-in for the
 * Viz graphics engine.  It attaches to the TwcVizGst shared-memory frame
 * ring (TwcVizGstClient in role TwcVizGstClientRole_Viz) and plays the
 * producer side: synthesizes test video (horizontal color bars: red/green/
 * blue thirds with a moving "white line" marker and optional VITC-hole and
 * override-color patterns) and test audio (1 kHz / 500 Hz sine tones with
 * per-channel level flags), stamps each frame with a synthetic timestamp
 * (VITC + serial timecode advanced one frame at a time at 29.97), and paces
 * itself against the pipeline's timestamps (frames-ahead resync logic).
 * TwcGfxSrc on the pipeline side consumes the ring exactly as it would a
 * real Viz feed.
 *
 * Sim options (SimVizStart's simOpt_ argument): tens digit = audSimOpt
 * (0 = quiet with periodic beeps and -103 dB levels, 1 = continuous tone,
 * 3 = gated tone), units digit = simOpt video pattern
 * (1/3 = scrolling white line, 2 = white line fixed at 2/3 height).
 *
 * Key data structures (DWARF-exact; see TwcVizGst.h types):
 *   TwcVizGstClient      - shm ring client (shm, shmMutex, lclEvent,
 *                          rmtEvent, frameQCcb queue of frames)
 *   TwcVizGstShm         - ring control block (vidWidth/vidHeight/
 *                          vidOffset/audOffset, timestamp[2] producer and
 *                          consumer time anchors)
 *   TwcVizGstFrameHeader - per-frame: timeStamp, timeDur, audFmt,
 *                          audSamples, audLevel[8], fillFrame; video at
 *                          vidOffset, audio at audOffset
 *
 * File-scope state: simOpt / audSimOpt / whiteTop / ov_color /
 * ov_color_active / stopThread / vizThread / ThreadID / timing accumulators
 * (totTicks_49713, nFrames_49714) / audio synthesis state
 * (audioSamplesPerVideo_49744[5] cadence table, aud_size_ix_49745,
 * sineTab_49748 = 1 kHz table, sineTab2_49749 = 500 Hz table, ix_49750 /
 * ix2_49751 phase counters).  Table contents for
 * audioSamplesPerVideo_49744 are .data (INFERRED to be the 29.97 sample
 * cadence 1602/1601/1602/1601/1602 -- the recovered code shows only the
 * 5-entry wrap and that 1602 is the nominal count).
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jPipeline/SimViz.c,
 * 5 functions at 0x00478da0..0x00479a8b.  SimViz has no header of its own in
 * the DWARF record; the four entry points are called from I2JPipeline.c's
 * debug commands.  Constants recovered from .rdata/.data: xmmword_4A9E80 =
 * {0x00FFFFFF x4} white fill; row colors 0xFF0000FF / 0xC00000FF (top
 * third), 0xFF00FF00 / 0xC000FF00 (middle), 0xFFFF0000 / 0xC0FF0000
 * (bottom); serial timecode wraps at 2589408 frames = 29.97 fps * 86400.
 * ============================================================================
 */

#include <math.h>        /* sin */
#include <stdlib.h>      /* malloc */
#include <string.h>      /* memset, memcpy */
#include <glib.h>
#include <windows.h>     /* CreateThread, Sleep */
#include "TwcVizGst.h"   /* TwcVizGstClient/Shm/FrameHeader + shm plumbing */
#include "TwcShmIpc.h"   /* TwcShmMutex_*, TwcShmQueue_*, TwcShmEvent_*,
                          * TwcShm_GetTicks */
#include "TwcVitc.h"     /* vitcToSerialTc, serialTcToVitc */

/* fwd: pipeline object (only the +148 flags byte is touched -- trace bit 4
 * enables the 300-frame status line) */
typedef struct I2JPipeline_s I2JPipeline;

void SetAudioLevels(TwcVizGstFrameHeader *frameHdr, int level);

/* Byte-rotation helpers reproducing the original's __ROL2__/__ROL4__ +
 * LOWORD() 32-bit endian shuffle (byte-swap) idiom exactly:
 *   x = (x & ~0xFFFF) | ROL16(x, 8); x = ROL32(x, 16); x = ... ROL16(x, 8);
 * net effect: swap the two 16-bit halves of the sample word. */
#define ROL16(x, n) ((unsigned short)((((unsigned short)(x)) << (n)) \
                    | (((unsigned short)(x)) >> (16 - (n)))))
#define ROL32(x, n) ((unsigned int)((((unsigned int)(x)) << (n)) \
                    | (((unsigned int)(x)) >> (32 - (n)))))
#define SWAP16_LOW(x) ((unsigned int)((x) & 0xFFFF0000u) | ROL16((x), 8))

/* ---- file-scope state (DWARF data symbols; see file header) ------------- */
static int   simOpt = 0;            /* video pattern select               */
static int   audSimOpt = 0;         /* audio pattern select               */
static int   whiteTop = 0;          /* white-line row / scroll position   */
static unsigned int ov_color;   /* :19, .bss 0x4d5880 (zero until SimVizOverrideColor) */
static int   ov_color_active = 0;   /* SimVizOverrideColor armed          */
static int   stopThread = 0;
static HANDLE vizThread = NULL;
static DWORD ThreadID = 0;
static gint64 totTicks_49713 = 0;   /* render-time accumulator (300 frames) */
static int   nFrames_49714 = 0;
static const int audioSamplesPerVideo_49744[5] = { 1602, 1601, 1602, 1602, 1601 };  /* :366, .rdata 0x4a9e60 */
static int   aud_size_ix_49745 = 0;
static int  *sineTab_49748 = NULL;  /* 1 kHz sine, 1698 entries           */
static int  *sineTab2_49749 = NULL; /* 500 Hz sine, 1698 entries          */
static int   ix_49750 = 0;          /* 1 kHz phase (mod 48)               */
static int   ix2_49751 = 0;         /* 500 Hz phase (mod 96)              */

/* white row fill constant (.rdata xmmword_4A9E80 = {0x00FFFFFF x4}) */
static const unsigned int WHITE_PIXEL = 0x00FFFFFFu;
#define WHITE_PIXEL_VEC _mm_set1_epi32(0x00FFFFFF)

/* ---------------------------------------------------------------------------
 * FUNCTION : SimVizThread                    (thread entry, stdcall)
 * ADDRESS  : 0x00478da0 .. 0x004799ba   (IDA ea 0x478da0)
 * SOURCE   : SimViz.c:90
 * SUMMARY  : Viz producer loop.  Waits for the pipeline to publish a fresh
 *            timestamp anchor, then per frame: allocates a frame slot from
 *            the shm queue, advances the synthetic VITC/PTS one 29.97 frame
 *            (duration alternates 33366667/33366666 ns so three frames =
 *            exactly 100100000 ns), renders the test pattern + tone audio,
 *            and wakes the consumer (TwcShmEvent_Wake(rmtEvent)).
 * NOTES    : `lpParam` is the I2JPipeline* passed by SimVizStart (flags at
 *            +148 bit 4 = periodic status trace).  The row fills below are
 *            the compiler-vectorized fills of the original (SSE stores +
 *            scalar prologue/epilogue for alignment); they are carried over
 *            with the recovered color constants.  The __ROL2__/__ROL4__
 *            chains are the original 32-bit endian (byte-swap) idiom used
 *            when packing big-endian audio samples.
 * ------------------------------------------------------------------------- */
DWORD WINAPI SimVizThread(LPVOID lpParam)
{
  TwcVizGstClient vg;
  TwcVizGstShm *shm;
  gint64 anchor_pts;
  int vidWidth, vidHeight;
  unsigned int row_bytes;
  unsigned int *whiteLine;
  TwcVizGstFrameHeader *frameHdr;
  LARGE_INTEGER ticks;              /* TwcShm_GetTicks returns the QPC
                                     * LARGE_INTEGER (see TwcShmIpc.h) */
  unsigned int frames_field = 0;    /* VITC frames byte of the frame  */
  unsigned int seconds = 0;         /* VITC seconds byte of the frame */
  int fss = 0;                      /* frames synthesized so far (trace)   */

  TwcVizGstClient_Init(&vg, TwcVizGstClientRole_Viz);
  TwcShmMutex_Lock(&vg.shmMutex, -1);
  shm = vg.shm;
  vg.shm->timestamp[1].vitcSn = -1;         /* consumer anchor: "no VITC yet" */
  anchor_pts = shm->timestamp[0].pts;
  TwcShmMutex_Unlock(&vg.shmMutex);

  vidWidth = vg.shm->vidWidth;
  vidHeight = vg.shm->vidHeight;
  if ( simOpt == 2 )
    whiteTop = 2 * vidHeight / 3;           /* fixed marker row */
  row_bytes = 4 * (unsigned int)vidWidth;

  /* one white scanline, pre-filled (vectorized fill, 0x00FFFFFF pixels) */
  whiteLine = (unsigned int *)malloc(row_bytes);
  {
    unsigned int i;
    unsigned int align = -((unsigned int)((unsigned char)whiteLine & 0xF) >> 2) & 3;
    if ( vidWidth <= (int)align )
      align = vidWidth;
    if ( (unsigned int)vidWidth <= 6 )
      align = vidWidth;
    i = 0;
    if ( align != 0 )
    {
      do
        whiteLine[i++] = WHITE_PIXEL;
      while ( align > i );
    }
    if ( vidWidth != (int)align )
    {
      unsigned int rest = vidWidth - align;
      unsigned int vec = rest >> 2;         /* dwords per SSE store */
      unsigned int vec_bytes = 4 * vec;
      if ( vec_bytes != 0 )
      {
        __m128i *v = (__m128i *)&whiteLine[align];
        unsigned int k = 0;
        __m128i w = WHITE_PIXEL_VEC;
        do
        {
          *v = w;
          ++k;
          ++v;
        }
        while ( k < vec );
        i += vec_bytes;
        if ( vec_bytes != rest )
          goto white_tail;
      }
      else
      {
white_tail:
        while ( vidWidth > (int)i )
          whiteLine[i++] = WHITE_PIXEL;
      }
    }
  }

  /* hold until the pipeline publishes a new anchor PTS */
  if ( vg.shm->timestamp[0].pts == anchor_pts )
  {
    do
      Sleep(30);
    while ( vg.shm->timestamp[0].pts == anchor_pts );
  }

  while ( stopThread == 0 )
  {
    int frames_ahead, expect_ahead;
    int n_synced = fss;

    /* ---- obtain a frame slot (waits on the local event when empty) ----- */
    for (;;)
    {
      TwcShmMutex_Lock(&vg.shmMutex, -1);
      frameHdr = (TwcVizGstFrameHeader *)TwcShmQueue_Alloc(&vg.frameQCcb);
      if ( frameHdr != NULL )
        break;
      TwcShmMutex_Unlock(&vg.shmMutex);
      TwcShmEvent_Wait(&vg.lclEvent, 1000);
    }

    /* ---- pacing: keep timestamp[1] <= 30 frames ahead of the input ----- */
    for (;;)
    {
      frames_ahead = vg.shm->timestamp[1].vitcSn - vg.shm->timestamp[0].vitcSn;
      if ( frames_ahead > 1294704 )
        frames_ahead -= 2589408;            /* serial-TC day wrap */
      else if ( frames_ahead <= -1294705 )
        frames_ahead += 2589408;
      expect_ahead = (int)((vg.shm->timestamp[1].pts
                            - vg.shm->timestamp[0].pts) / 33366666);

      if ( (unsigned int)(frames_ahead - expect_ahead + 3) > 6
        && (unsigned int)(expect_ahead + 29) <= 0x58 )
      {
        /* small drift: snap our anchor to input + expect_ahead frames */
        g_printerr("SimViz: Small Resync: Frames Ahead %d:%d\n",
                   frames_ahead, expect_ahead);
        {
          TwcVizGstShm *s = vg.shm;
          int sn;
          vg.shm->timestamp[1] = vg.shm->timestamp[0];
          s->timestamp[1].pts += 33366666LL * expect_ahead;
          sn = expect_ahead + s->timestamp[1].vitcSn;
          if ( sn <= 2589407 )
            s->timestamp[1].vitcSn = sn + (sn < 0 ? 0x2782E0 : 0);
          else
            s->timestamp[1].vitcSn = sn - 2589408;
          frames_ahead = expect_ahead;
          n_synced = 0;
          goto pacing_done;
        }
      }
      if ( (unsigned int)(frames_ahead + 5) > 0x131 )
      {
        /* way off (ahead > 300 or behind): hard resync to the input anchor */
        g_printerr("SimViz: Resync: Frames Ahead %d:%d\n",
                   frames_ahead, expect_ahead);
        vg.shm->timestamp[1] = vg.shm->timestamp[0];
        frames_ahead = 0;
        n_synced = 0;
        goto pacing_done;
      }
      if ( n_synced % 300 == 299
        && ((*((unsigned char *)lpParam + 148)) & 4) != 0 )
        break;                              /* periodic status line below */
pacing_done:
      if ( frames_ahead <= 29 )
        goto advance;
      /* too far ahead: let the consumer catch up */
      TwcShmMutex_Unlock(&vg.shmMutex);
      Sleep(30);
      TwcShmMutex_Lock(&vg.shmMutex, -1);
    }
    g_printerr("SimViz: framesAhead=%d, synched for %d\n", frames_ahead, n_synced);
    if ( frames_ahead > 29 )
    {
      TwcShmMutex_Unlock(&vg.shmMutex);
      Sleep(30);
      TwcShmMutex_Lock(&vg.shmMutex, -1);
    }

advance:
    /* ---- advance the synthetic time base exactly one 29.97 frame ------ */
    {
      int sn = vg.shm->timestamp[1].vitcSn + 1;
      if ( sn >= 2589408 )
        sn -= 2589408;
      vg.shm->timestamp[1].vitcSn = sn;
      vg.shm->timestamp[1].vitc = serialTcToVitc(sn, 1);
      {
        /* 33366667 ns except every third frame 33366666 ns (avg 33 1/3 ms) */
        int dur = (n_synced % 3 != 0) ? 33366667 : 33366666;
        frameHdr->timeDur = dur;
        vg.shm->timestamp[1].pts += (unsigned int)dur;
      }
    }
    TwcShmMutex_Unlock(&vg.shmMutex);

    fss = n_synced + 1;
    frameHdr->timeStamp = vg.shm->timestamp[1];
    ticks = TwcShm_GetTicks();

    /* ---- video: three-band test pattern with marker line -------------- */
    {
      guint32 vitc = (guint32)frameHdr->timeStamp.vitc;
      frames_field = vitc & 0xFF;         /* VITC frames     */
      seconds = (vitc >> 8) & 0xFF;       /* VITC seconds    */
      int row;
      unsigned int *px = (unsigned int *)((char *)frameHdr + vg.shm->vidOffset);
      unsigned int *row_ptr = px;
      unsigned int ov = ov_color;
      int opt = simOpt;
      unsigned int mark_col = vidWidth * seconds / 0x3C; /* marker column */
      unsigned int sec10 = seconds % 0xA;

      for ( row = 0; row < vidHeight; ++row, row_ptr = (unsigned int *)((char *)row_ptr + row_bytes),
            px = (unsigned int *)((char *)px + row_bytes) )
      {
        /* band colors (opaque + 0xC0-alpha variants for the overlay) */
        guint32 c_opaque, c_alpha, fill;
        if ( row < vidHeight / 3 )
        {
          c_opaque = 0xFF0000FFu;
          c_alpha  = 0xC00000FFu;
        }
        else
        {
          c_opaque = (2 * vidHeight / 3 <= row) ? 0xFFFF0000u : 0xFF00FF00u;
          c_alpha  = (2 * vidHeight / 3 <= row) ? 0xC0FF0000u : 0xC000FF00u;
        }

        if ( ov_color_active != 0 )
        {
          /* override-color mode (SimVizOverrideColor): solid `ov` rows.
           * White override is treated as "no override" -> plain white row,
           * exactly as the recovered branches fall through to the row copy. */
          fill = ov;
          if ( ov == 0xFFFFFF )
            goto copy_white;
          if ( opt == 3 )
            goto fill_row;          /* marker band + marker pixel */
          goto fill_row_scroll;     /* solid fill below whiteTop... */
        }
        if ( opt == 3 )
        {
          /* scrolling thin marker band */
          if ( whiteTop <= row && whiteTop + 3 >= row )
          {
            fill = c_opaque;
fill_row:
            /* vectorized row fill with `fill` (SSE + scalar tails) */
            {
              unsigned int i = 0;
              unsigned int align = -((unsigned int)((unsigned char)px & 0xF) >> 2) & 3;
              unsigned int *dst = px;
              if ( vidWidth <= (int)align )
                align = vidWidth;
              if ( (unsigned int)vidWidth <= 6 )
                align = vidWidth;
              if ( align != 0 )
              {
                do
                {
                  *dst++ = fill;
                  ++i;
                }
                while ( i < align );
              }
              if ( vidWidth != (int)align )
              {
                unsigned int rest = vidWidth - align;
                unsigned int vec = rest >> 2;
                unsigned int vec_bytes = 4 * vec;
                if ( vec_bytes != 0 )
                {
                  __m128i *v = (__m128i *)&px[align];
                  __m128i q = _mm_shuffle_epi32(_mm_cvtsi32_si128(fill), 0);
                  unsigned int k = 0;
                  do
                  {
                    *v = q;
                    ++k;
                    ++v;
                  }
                  while ( vec > k );
                  i += vec_bytes;
                  dst += vec_bytes;
                  if ( vec_bytes != rest )
                    goto fill_tail;
                }
                else
                {
fill_tail:
                  {
                    unsigned int *base = &dst[-i];
                    do
                      base[i++] = fill;
                    while ( vidWidth > (int)i );
                  }
                }
              }
            }
            /* end-of-decade seconds get a black/white marker pixel */
            if ( sec10 != 0 )
            {
              if ( sec10 != 9 )
                fill = 0xFFFFFFFFu;         /* -1 */
            }
            else
            {
              fill = 0xFF000000u;           /* -16777216 */
            }
            *(__m128i *)&px[mark_col] =
                _mm_shuffle_epi32(_mm_cvtsi32_si128(fill), 0);
            continue;
          }
        }
        else if ( whiteTop <= row )
        {
          fill = c_alpha;
fill_row_scroll:
          /* vectorized row fill with `fill` (same shape as above) */
          {
            unsigned int i = 0;
            unsigned int align = -((unsigned int)((unsigned char)px & 0xF) >> 2) & 3;
            unsigned int *dst = px;
            if ( vidWidth <= (int)align )
              align = vidWidth;
            if ( (unsigned int)vidWidth <= 6 )
              align = vidWidth;
            if ( align != 0 )
            {
              do
              {
                *dst++ = fill;
                ++i;
              }
              while ( align > i );
            }
            if ( vidWidth != (int)align )
            {
              unsigned int rest = vidWidth - align;
              unsigned int vec = rest >> 2;
              unsigned int vec_bytes = 4 * vec;
              if ( vec_bytes != 0 )
              {
                __m128i *v = (__m128i *)&px[align];
                __m128i q = _mm_shuffle_epi32(_mm_cvtsi32_si128(fill), 0);
                unsigned int k = 0;
                do
                {
                  *v = q;
                  ++k;
                  ++v;
                }
                while ( k < vec );
                i += vec_bytes;
                dst += vec_bytes;
                if ( rest != vec_bytes )
                  goto fill_tail2;
              }
              else
              {
fill_tail2:
                {
                  unsigned int *base = &dst[-i];
                  do
                    base[i++] = fill;
                  while ( vidWidth > (int)i );
                }
              }
            }
          }
          continue;
        }
        /* default band: white scanline */
copy_white:
        memcpy(px, whiteLine, row_bytes);
      }
      /* scroll/wrap the marker row for the next frame */
      if ( opt == 1 || opt == 3 )
      {
        int nt = 0;
        if ( vidHeight > whiteTop + 4 )
          nt = whiteTop + 4;
        whiteTop = nt;
      }
      else
      {
        int nt = whiteTop + 2;
        if ( vidHeight == whiteTop + 2 )
          nt = 2 * vidHeight / 3;
        whiteTop = nt;
      }
    }

    /* ---- render timing stats (300-frame windows) ---------------------- */
    totTicks_49713 += TwcShm_GetTicks().QuadPart - ticks.QuadPart;
    if ( ++nFrames_49714 > 299 )
    {
      nFrames_49714 = 0;
      totTicks_49713 = 0;
    }

    /* ---- audio: 6-channel tone test pattern --------------------------- */
    {
      int nsamples = audioSamplesPerVideo_49744[aud_size_ix_49745];
      int *tab1;
      if ( aud_size_ix_49745 == 4 )
        aud_size_ix_49745 = 0;
      else
        ++aud_size_ix_49745;

      tab1 = sineTab_49748;
      if ( tab1 == NULL )
      {
        /* lazily synthesize the 1 kHz / 500 Hz tables (1698 samples each);
         * amplitude scaled by `scale` (1 for most modes, 16 otherwise) */
        int scale = (audSimOpt == 1) ? 1 : ((audSimOpt == 3) ? 1 : 16);
        double rowc = (double)scale;
        double s1 = 0.0, s2 = 0.0;
        int i = 0;
        sineTab_49748 = (int *)g_malloc(1698 * sizeof(int));
        sineTab2_49749 = (int *)g_malloc(1698 * sizeof(int));
        tab1 = sineTab_49748;
        for (;;)
        {
          unsigned int s;
          /* byte-shuffled 32-bit sample (original __ROL2__/__ROL4__ idiom) */
          s = (unsigned int)(s1 * 2147483647.0 / rowc);
          s = SWAP16_LOW(s);
          s = ROL32(s, 16);
          s = SWAP16_LOW(s);
          sineTab_49748[i] = (int)s;
          s = (unsigned int)(s2 * 2147483647.0 / rowc);
          s = SWAP16_LOW(s);
          s = ROL32(s, 16);
          s = SWAP16_LOW(s);
          sineTab2_49749[i++] = (int)s;
          if ( i == 1698 )
            break;
          {
            double n = (double)i;
            double a = sin((n * 1000.0 + n * 1000.0) * 3.141592653589793 / 48000.0);
            s2 = sin((n * 500.0 + n * 500.0) * 3.141592653589793 / 48000.0);
            s1 = a;
          }
        }
      }

      memset((char *)frameHdr + vg.shm->audOffset, 0, 0x9630u);  /* 38448 B */
      frameHdr->audLevel[0] = 0;
      frameHdr->audLevel[1] = 0;
      frameHdr->audLevel[2] = 0;
      frameHdr->audLevel[3] = 0;
      frameHdr->audLevel[4] = 0;
      frameHdr->audLevel[5] = 0;
      frameHdr->audFmt = TwcVizGstAudFmt_62_lr;
      frameHdr->audSamples = nsamples;

      if ( audSimOpt != 0 )
      {
        TwcVizGstFrameHeader *aud = (TwcVizGstFrameHeader *)
            ((char *)frameHdr + vg.shm->audOffset);
        int gate;
        if ( audSimOpt == 1 )
        {
          SetAudioLevels(frameHdr, -1);
          gate = (seconds % 0xA > 4);       /* silent on the second half */
        }
        else if ( audSimOpt == 3 )
        {
          SetAudioLevels(frameHdr, -1);
          if ( seconds % 0xA > 4 )
          {
            SetAudioLevels(frameHdr, 0);
            gate = 1;
          }
          else
            gate = 0;
        }
        else
          goto audio_done;

        if ( !gate )
        {
          int i = 0;
          int *p1 = &tab1[ix_49750];
          int phase2 = ix2_49751;
          int *p2 = &sineTab2_49749[ix2_49751];
          int *out = (int *)aud;
          if ( nsamples > 0 )
          {
            for ( i = 0; i != nsamples; ++i )
            {
              out[0] = p1[i];     /* ch 0 */
              out[1] = p1[i];     /* ch 1 */
              out[3] = p2[i];     /* ch 3: 500 Hz */
              out += 6;           /* 6 interleaved channels, 24 B/frame */
            }
          }
          ix_49750 = (i + ix_49750) % 48;    /* 1 kHz period  (48 samples)  */
          ix2_49751 = (i + phase2) % 96;     /* 500 Hz period (96 samples)  */
        }
      }
      else
      {
        /* quiet mode: -103 dB levels except for a short beep when the
         * seconds field ticks over and frames <= 14 */
        TwcVizGstFrameHeader *aud = (TwcVizGstFrameHeader *)
            ((char *)frameHdr + vg.shm->audOffset);
        if ( (unsigned int)(seconds % 10) - 2 > 6 )   /* s%10 in {0,1,9} */
        {
          SetAudioLevels(frameHdr, -103);
          if ( seconds % 10 == 0 && frames_field <= 0xEu )
          {
            int i = 0;
            int *p1 = &tab1[ix_49750];
            int phase2 = ix2_49751;
            int *p2 = &sineTab2_49749[ix2_49751];
            int *out = (int *)aud;
            if ( nsamples > 0 )
            {
              for ( i = 0; i != nsamples; ++i )
              {
                out[0] = p1[i];
                out[1] = p1[i];
                out[3] = p2[i];
                out += 6;
              }
            }
            ix_49750 = (i + ix_49750) % 48;
            ix2_49751 = (i + phase2) % 96;
          }
        }
      }
audio_done:
      ;
    }

    /* ---- publish the frame -------------------------------------------- */
    TwcShmMutex_Lock(&vg.shmMutex, -1);
    TwcShmQueue_Put(&vg.frameQCcb);
    TwcShmMutex_Unlock(&vg.shmMutex);
    TwcShmEvent_Wake(&vg.rmtEvent);
  }
  return 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : SimVizOverrideColor
 * ADDRESS  : 0x004799bc .. 0x004799d0   (IDA ea 0x4799bc)
 * SOURCE   : SimViz.c:23
 * SUMMARY  : Force every synthesized row to `ov_color_` (debug command
 *            hook from I2JPipeline.c).
 * ------------------------------------------------------------------------- */
void SimVizOverrideColor(unsigned int ov_color_)
{
  ov_color = ov_color_;
  ov_color_active = 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : SimVizStart
 * ADDRESS  : 0x004799d0 .. 0x00479a62   (IDA ea 0x4799d0)
 * SOURCE   : SimViz.c:47
 * SUMMARY  : Decode simOpt_ (tens = audio mode, units = video pattern) and
 *            spawn SimVizThread on a Win32 thread.  Returns the thread id
 *            (0 also means failure after the "Can't create viz thread"
 *            message).
 * ------------------------------------------------------------------------- */
int SimVizStart(I2JPipeline *pl, int simOpt_)
{
  simOpt = simOpt_ % 10;
  audSimOpt = simOpt_ / 10;
  vizThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SimVizThread,
                           pl, 0, &ThreadID);
  if ( vizThread == NULL )
    puts("Can't create viz thread");
  return (int)ThreadID;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : SimVizStop
 * ADDRESS  : 0x00479a64 .. 0x00479a6f   (IDA ea 0x479a64)
 * SOURCE   : SimViz.c:71
 * SUMMARY  : Ask the producer loop to exit at the next frame boundary.
 * ------------------------------------------------------------------------- */
void SimVizStop(void)
{
  stopThread = 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : SetAudioLevels                   (DWARF name _SetAudioLevels)
 * ADDRESS  : 0x00479a70 .. 0x00479a8b   (IDA ea 0x479a70)
 * SOURCE   : SimViz.c:77
 * SUMMARY  : Set all six channel level bytes of a frame header.
 * ------------------------------------------------------------------------- */
void SetAudioLevels(TwcVizGstFrameHeader *frameHdr, int level)
{
  frameHdr->audLevel[0] = level;
  frameHdr->audLevel[1] = level;
  frameHdr->audLevel[2] = level;
  frameHdr->audLevel[3] = level;
  frameHdr->audLevel[4] = level;
  frameHdr->audLevel[5] = level;
}
