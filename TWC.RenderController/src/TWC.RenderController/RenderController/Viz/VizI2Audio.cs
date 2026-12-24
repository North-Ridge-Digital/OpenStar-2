using System.Collections.Generic;
using System;
using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz
{
	public class VizI2Audio : VizAudio
	{
		public class VizI2AudioComparer : IComparer<VizI2Audio>
		{
			public virtual int Compare(VizI2Audio x, VizI2Audio y)
			{
				return VizAudio.Comparer.Compare(x, y);
			}
		}

		private static VizI2AudioComparer comparer = new VizI2AudioComparer();

		private string path;

		private bool allowTruncate;

		private int mode;

		public new static VizI2AudioComparer Comparer => comparer;

		public VizI2Audio(string path, double volume, double balance, int startFrame, int endFrame, int track, double inputVolume, bool truncate, int mode, VizScene scene)
			: base(volume, balance, startFrame, endFrame, track, inputVolume, scene, mode)
		{
			this.path = path;
			allowTruncate = truncate;
			this.mode = mode;
		}

		public void ResolveAudioClip(VizDirector director, long durationLimit, VizDataReference vdr)
		{
			double absoluteStart = director.CalcAbsoluteTime(base.StartFrame, durationLimit);
			double absoluteEnd = director.CalcAbsoluteTime(base.EndFrame, durationLimit, end: true);
			double maxAudioDuration = absoluteEnd - absoluteStart;
			if (mode == 3)
			{
				maxAudioDuration = durationLimit;
			}
			int idx = 0;
			bool foundClip = false;
			bool clipsRemaining = true;
			duration = 0.0;
			audioClip = null;
			while (clipsRemaining && !foundClip)
			{
				string clip = $"vocalClip{idx}";
				string clipLength = $"vocalClip{idx}Length";
				if (vdr.DataTable.ContainsKey(clip) && vdr.DataTable.ContainsKey(clipLength))
				{
					string clipName = vdr.DataTable[clip];
					string clipDurationString = vdr.DataTable[clipLength];
					if (!string.IsNullOrEmpty(clipName) && !string.IsNullOrEmpty(clipDurationString))
					{
						double clipDuration = Convert.ToDouble(clipDurationString);
						clipDuration *= 30.0;
						if (allowTruncate)
						{
							duration = maxAudioDuration;
							audioClip = clipName;
							foundClip = true;
						}
						if (!foundClip && clipDuration <= maxAudioDuration)
						{
							duration = clipDuration;
							audioClip = clipName;
							foundClip = true;
						}
					}
					idx++;
				}
				else
				{
					clipsRemaining = false;
				}
			}
		}

		public string Path => path;

		public bool AllowTruncate => allowTruncate;

		public int Mode => mode;
	}
}
