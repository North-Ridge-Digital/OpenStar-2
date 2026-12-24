using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Xml;

namespace TWC.I2.PlaylistManagement
{
	public class PlaylistInfo
	{
		public readonly XmlDocument Xml;

		public readonly int NominalDuration;

		public readonly int ActualDuration;

		public readonly bool ReloadAndRepeat;

		public readonly bool IsEmpty;

		public readonly bool HasSingleFixedProduct;

		public PlaylistInfo(XmlDocument doc, int nominalDuration, int actualDuration, bool reloadAndRepeat, List<Product> products)
		{
			Xml = doc;
			NominalDuration = nominalDuration;
			ActualDuration = actualDuration;
			ReloadAndRepeat = reloadAndRepeat;
			if (products == null)
			{
				IsEmpty = true;
				HasSingleFixedProduct = false;
				return;
			}
			IsEmpty = products.Count == 0 || products.Sum((Product p) => p.Duration) == 0;
			HasSingleFixedProduct = products.Count == 1 || products[0].PlProps.RepeatInterval == 1;
		}

		public override string ToString()
		{
			return "PlaylistInfo(NominalDuration:" + NominalDuration + ", ActualDuration:" + ActualDuration + ", ReloadAndRepeat:" + ReloadAndRepeat + ", IsEmpty:" + IsEmpty + ")";
		}

		public static string ToString(IEnumerable<PlaylistInfo> list)
		{
			StringBuilder b = new StringBuilder();
			b.Append("List of BuiltPlaylistInfo: ");
			int pos = b.Length;
			int i = 0;
			foreach (PlaylistInfo bpi in list)
			{
				b.AppendLine();
				b.Append("\t[").Append(i++).Append("] ")
					.Append(bpi.ToString());
			}
			b.Insert(pos, i + " elements");
			return b.ToString();
		}
	}
}
