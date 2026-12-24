using System.Collections.Generic;
using System.Xml.Serialization;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("VocalSequence")]
	public class VocalSequence
	{
		private class VocalClipComparer : IComparer<VocalClip>
		{
			public int Compare(VocalClip x, VocalClip y)
			{
				return y.MaxDuration - x.MaxDuration;
			}
		}

		private string srcRec;

		private string dstRec;

		private List<string> vocalElements = new List<string>();

		private List<VocalClip> vocalClips = new List<VocalClip>();

		private List<ClipGroup> clipGroups = new List<ClipGroup>();

		[XmlElement("srcRec")]
		public string SrcRec
		{
			get
			{
				return srcRec;
			}
			set
			{
				srcRec = value;
			}
		}

		[XmlElement("dstRec")]
		public string DstRec
		{
			get
			{
				return dstRec;
			}
			set
			{
				dstRec = value;
			}
		}

		[XmlArray("elements")]
		[XmlArrayItem("element")]
		public List<string> VocalElements
		{
			get
			{
				return vocalElements;
			}
			set
			{
				vocalElements = value;
			}
		}

		[XmlArray("vocalClips")]
		public List<VocalClip> VocalClips
		{
			get
			{
				return vocalClips;
			}
			set
			{
				vocalClips = value;
			}
		}

		[XmlArray("clipGroups")]
		public List<ClipGroup> ClipGroups
		{
			get
			{
				return clipGroups;
			}
			set
			{
				clipGroups = value;
			}
		}

		public void SortVocalClips()
		{
			vocalClips.Sort(new VocalClipComparer());
		}
	}
}
