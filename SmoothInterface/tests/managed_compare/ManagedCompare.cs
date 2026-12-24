// ManagedCompare.cs - drives imagesmooth2.SmoothImage the way GDIRadarFullSteps.DoSmoothing does
// and prints, per case, the five scores/densities and an FNV-1a hash of the output pixels.
// Compiled twice by tests/managed_compare.ps1: for CLR 2 against the original SmoothInterface.dll
// and for CLR 4 against the rebuilt one; the two outputs must be identical.
using System;
using System.Runtime.InteropServices;
using imagesmooth2;

static class ManagedCompare
{
    static uint rng = 2463534242u;
    static uint Next() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

    // Colours of the built-in input palette (imagesmooth2 0x10017008), as R<<16 | G<<8 | B.
    static readonly int[] Rain = { 0x55CC40, 0x009900, 0x006600, 0xBFCC55, 0xBF9900, 0xFF3300, 0xBF3300, 0x800000, 0x400000 };
    static readonly int[] Snow = { 0x969696, 0xA5A5A5, 0xB4B4B4, 0xC3C3C3, 0xD2D2D2, 0xDCDCDC, 0xE6E6E6 };
    static readonly int[] Mix = { 0xEB82D7, 0xD05EB0, 0xBE4696, 0xAA3282 };

    static int[] MakeImage(int w, int h, int margin)
    {
        int[] img = new int[w * h];
        double cx = w * (0.3 + (Next() % 40) / 100.0), cy = h * (0.3 + (Next() % 40) / 100.0);
        double sx = w / 5.0 + Next() % 10, sy = h / 5.0 + Next() % 10;
        for (int y = margin; y < h - margin; y++)
            for (int x = margin; x < w - margin; x++)
            {
                double f = Math.Exp(-((x - cx) * (x - cx) / (2 * sx * sx) + (y - cy) * (y - cy) / (2 * sy * sy)));
                f += ((Next() % 1000) / 1000.0 - 0.5) * 0.2;
                if (f < 0.15) { if (Next() % 4 == 0) img[y * w + x] = 0x141414; continue; }
                int[] pal = x < cx - sx / 2 ? Snow : (y < cy ? Rain : Mix);
                int k = Math.Min(pal.Length - 1, (int)((f - 0.15) * pal.Length * 1.3));
                img[y * w + x] = pal[k] | (int)((Next() & 0xFF) << 24);
            }
        return img;
    }

    static unsafe void RunCase(int w, int h, short radius, short scale, float round, short drop, short gauss, int margin)
    {
        int[] scan = MakeImage(w, h, margin);
        string line;
        using (SmoothImage s = new SmoothImage(scan, (short)w, (short)h, radius, scale, round, drop, gauss, true))
        {
            byte* p = s.ProcessImage();
            line = string.Format("{0}x{1} r={2} s={3} round={4} drop={5} gauss={6}:", w, h, radius, scale, round, drop, gauss);
            for (int i = 0; i < 5; i++)
                line += string.Format(" {0}={1}/{2}", (PrecipitationTypes)i, s.GetPrecipitationScore((PrecipitationTypes)i),
                                      s.GetPrecipitationDensity((PrecipitationTypes)i));
            Marshal.Copy((IntPtr)p, scan, 0, w * h);
        }
        uint hash = 2166136261u;
        foreach (int v in scan) { hash = (hash ^ (uint)v) * 16777619u; }
        Console.WriteLine(line + " hash=" + hash.ToString("X8"));
    }

    static unsafe int Main()
    {
        Console.WriteLine("runtime " + Environment.Version + ", loadColorValuesIfChanged=" + SmoothImage.loadColorValuesIfChanged());
        // SmoothConfig.xml parameter sets, 30 px buffer as in GDIRadarFullSteps.
        RunCase(260, 200, 8, 7, 0.9f, 0, 0, 30);
        RunCase(260, 200, 4, 8, 0.5f, 0, 0, 30);
        RunCase(260, 200, 0, 14, 0.5f, 0, 0, 30);
        RunCase(260, 200, 0, 8, 0.5f, 0, 0, 30);
        RunCase(400, 300, 8, 7, 0.9f, 2, 1, 30);
        RunCase(400, 300, 4, 8, 0.5f, 3, 1, 30);
        RunCase(400, 300, 0, 8, 0.5f, 1, 1, 30);
        // byte[] constructor.
        byte[] bytes = new byte[64 * 48 * 4];
        for (int i = 16 * 64 + 20; i < 32 * 64; i++) { bytes[4 * i] = 64; bytes[4 * i + 1] = 204; bytes[4 * i + 2] = 85; }
        SmoothImage b = new SmoothImage(bytes, 64, 48, 4, 8, 0.5f, 0, 0, false);
        b.ProcessImage();
        Console.WriteLine("byte[] ctor: total=" + b.GetPrecipitationScore(PrecipitationTypes.Total) + " density=" +
                          b.GetPrecipitationDensity(PrecipitationTypes.Total));
        b.Dispose();
        return 0;
    }
}
