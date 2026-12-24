using System.Collections.Generic;
using System.Xml.Serialization;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("clipGroup")]
	public class ClipGroup
	{
		private List<ClipGroupEntry> entries = new List<ClipGroupEntry>();

		[XmlArray("entries")]
		public List<ClipGroupEntry> Entries
		{
			get
			{
				return entries;
			}
			set
			{
				entries = value;
			}
		}

		public ClipGroupEntry FindEntry(string code)
		{
			if (code != null)
			{
				foreach (ClipGroupEntry cge in entries)
				{
					if (cge.Code == code)
					{
						return cge;
					}
				}
			}
			return null;
		}

		public bool Valid()
		{
			foreach (ClipGroupEntry cge in entries)
			{
				if ((cge.FileNames.Count == 0 || !cge.Exists()) && cge.Required)
				{
					return false;
				}
			}
			entries.Sort((ClipGroupEntry x, ClipGroupEntry y) => x.Order - y.Order);
			return true;
		}
	}
}
