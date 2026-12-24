using System.Collections.Generic;
using System.Text;
using System.Xml;
using System;
using TWC.Util;

namespace TWC.I2.PlaylistManagement
{
	public class PlaylistParameters
	{
		public const string LDL_FLAVOR = "ldl";

		public const string SIDEBAR_FLAVOR = "sidebar";

		private const string XmlTag = "PlaylistParameters";

		public string PresentationId;

		public readonly int Duration;

		public readonly string Logo;

		public readonly string TagInstanceId;

		public readonly string PreRoll;

		public IEnumerable<string> FlavorList
		{
			get
			{
				if (Flavor != null)
				{
					try
					{
						string[] array = Flavor.Split(new char[1] { ';' }, StringSplitOptions.RemoveEmptyEntries);
						for (int i = 0; i < array.Length; i++)
						{
							yield return array[i];
						}
					}
					finally
					{
					}
				}
				if (!string.IsNullOrWhiteSpace(Logo))
				{
					yield return Logo;
				}
			}
		}

		public string Flavor { get; set; }

		public int Iteration { get; set; }

		public int ActualDuration { get; set; }

		public bool ReloadAndRepeat { get; set; }

		public PlaylistParameters(string id, string flavor, int duration, int iteration = 0, string logo = null, string tagInstanceId = null, string preRoll = null)
		{
			PresentationId = id;
			Flavor = flavor;
			ActualDuration = (Duration = duration);
			Iteration = iteration;
			Logo = logo;
			TagInstanceId = tagInstanceId;
			PreRoll = preRoll;
			ReloadAndRepeat = false;
		}

		public PlaylistParameters(XmlElement element)
		{
			if (element.Name != "PlaylistParameters" && element.SelectSingleNode("PlaylistParameters") is XmlElement e)
			{
				element = e;
			}
			PresentationId = XmlUtil.GetChildNodeValue(element, "PresentationId");
			Flavor = XmlUtil.GetChildNodeValue(element, "Flavor");
			Duration = XmlUtil.GetChildNodeValue(element, "Duration", 0);
			Iteration = XmlUtil.GetChildNodeValue(element, "Iteration", 0);
			Logo = XmlUtil.GetChildNodeValue(element, "Logo");
			TagInstanceId = XmlUtil.GetChildNodeValue(element, "TagInstanceId");
			PreRoll = XmlUtil.GetChildNodeValue(element, "PreRoll");
			ReloadAndRepeat = XmlUtil.GetChildNodeValue(element, "ReloadAndRepeat", deflt: false);
		}

		public override string ToString()
		{
			return "PlaylistParameters(Id:" + (PresentationId ?? "null") + ", Flavor:" + (Flavor ?? "null") + ", Duration:" + Duration + ", ActualDuration:" + ActualDuration + ", Iteration:" + Iteration + ", Logo:" + (Logo ?? "null") + ", TagInstanceId:" + (TagInstanceId ?? "null") + ", PreRoll:" + (PreRoll ?? "null") + ", ReloadAndRepeat:" + ReloadAndRepeat + ")";
		}

		public XmlElement AddXmlElement(XmlNode parent)
		{
			XmlElement element = XmlUtil.CreateElement(parent, "PlaylistParameters");
			XmlUtil.CreateElement(element, "PresentationId", PresentationId);
			XmlUtil.CreateElement(element, "Flavor", Flavor);
			XmlUtil.CreateElement(element, "Duration", Duration);
			XmlUtil.CreateElement(element, "Iteration", Iteration);
			if (!string.IsNullOrWhiteSpace(Logo))
			{
				XmlUtil.CreateElement(element, "Logo", Logo);
			}
			if (!string.IsNullOrWhiteSpace(TagInstanceId))
			{
				XmlUtil.CreateElement(element, "TagInstanceId", TagInstanceId);
			}
			if (!string.IsNullOrWhiteSpace(PreRoll))
			{
				XmlUtil.CreateElement(element, "PreRoll", PreRoll);
			}
			XmlUtil.CreateElement(element, "ReloadAndRepeat", ReloadAndRepeat);
			return element;
		}

		public PlaylistParameters CreateNextIterationParameters()
		{
			int nextIteration = Iteration + 1;
			string nextId;
			if (nextIteration == 1)
			{
				nextId = PresentationId + "_1";
			}
			else
			{
				int underscore = PresentationId.LastIndexOf('_');
				nextId = ((underscore >= 0) ? (PresentationId.Substring(0, underscore) + "_" + nextIteration) : (PresentationId + "_" + nextIteration));
			}
			return new PlaylistParameters(nextId, Flavor, Duration, nextIteration, Logo, TagInstanceId, PreRoll);
		}

		public string CreateLoadCommand()
		{
			StringBuilder b = new StringBuilder();
			b.AppendFormat("loadPres(PresentationId={0},Flavor={1},Duration={2},Iteration={3}", PresentationId, Flavor, Duration, Iteration);
			if (!string.IsNullOrWhiteSpace(Logo))
			{
				b.AppendFormat("Logo={0}", Logo);
			}
			if (!string.IsNullOrWhiteSpace(TagInstanceId))
			{
				b.AppendFormat("TagInstanceId={0}", TagInstanceId);
			}
			b.Append(")");
			return b.ToString();
		}

		public string CreateRunCommand(DateTimeFrames runTime)
		{
			return $"runPres(PresentationId={PresentationId},StartTime={runTime.ToString()})";
		}

		public string CreateCancelCommand(DateTimeFrames cancelTime)
		{
			string id = PresentationId;
			return $"cancelPres(PresentationId={id},StartTime={cancelTime})";
		}
	}
}
