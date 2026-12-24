using System.Xml.Serialization;
using System.Xml;

namespace TWC.I2.Bulletin
{
	[XmlType("BulletinInfo")]
	public class BulletinInfo
	{

		public static BulletinInfo CreateFromNode(XmlNode node)
		{
			XmlSerializer xs = new XmlSerializer(typeof(BulletinInfo));
			XmlNodeReader nr = new XmlNodeReader(node);
			return (BulletinInfo)xs.Deserialize(nr);
		}
		private string phenomena = "";

		private string significance = "";

		private string action = "";

		private bool enabled;

		private bool immediateAction;

		private int category;

		private int visualStyle;

		private int priority;

		private bool multiArea;

		private string label = "";

		private int audioStyle;

		private int maxDisplaySeconds;

		private string text = "";

		private string textElementOverride = "";

		private string compressedText = "";

		private int compressedAudioStyle;

		private int intervalOnSeconds;

		private int intervalOffSeconds;

		private string ttsAudioClip;

		private int ttsAudioClipMilliseconds;

		[XmlIgnore]
		public string Key => Phenomena + Significance + Action;

		[XmlAttribute("phenomena")]
		public string Phenomena
		{
			get
			{
				return phenomena;
			}
			set
			{
				phenomena = value;
			}
		}

		[XmlAttribute("significance")]
		public string Significance
		{
			get
			{
				return significance;
			}
			set
			{
				significance = value;
			}
		}

		[XmlAttribute("action")]
		public string Action
		{
			get
			{
				return action;
			}
			set
			{
				action = value;
			}
		}

		public bool Enabled
		{
			get
			{
				return enabled;
			}
			set
			{
				enabled = value;
			}
		}

		public bool ImmediateAction
		{
			get
			{
				return immediateAction;
			}
			set
			{
				immediateAction = value;
			}
		}

		public int Category
		{
			get
			{
				return category;
			}
			set
			{
				category = value;
			}
		}

		public int VisualStyle
		{
			get
			{
				return visualStyle;
			}
			set
			{
				visualStyle = value;
			}
		}

		public int Priority
		{
			get
			{
				return priority;
			}
			set
			{
				priority = value;
			}
		}

		public bool MultiArea
		{
			get
			{
				return multiArea;
			}
			set
			{
				multiArea = value;
			}
		}

		public string Label
		{
			get
			{
				return label;
			}
			set
			{
				if (!string.IsNullOrEmpty(value))
				{
					label = value.Trim();
				}
				else
				{
					label = value;
				}
			}
		}

		public int AudioStyle
		{
			get
			{
				return audioStyle;
			}
			set
			{
				audioStyle = value;
			}
		}

		public int MaxDisplaySeconds
		{
			get
			{
				return maxDisplaySeconds;
			}
			set
			{
				maxDisplaySeconds = value;
			}
		}

		public string Text
		{
			get
			{
				return text;
			}
			set
			{
				if (!string.IsNullOrEmpty(value))
				{
					text = value.Trim();
				}
				else
				{
					text = value;
				}
			}
		}

		public string TextElementOverride
		{
			get
			{
				return textElementOverride;
			}
			set
			{
				textElementOverride = value;
			}
		}

		public string CompressedText
		{
			get
			{
				return compressedText;
			}
			set
			{
				compressedText = value;
			}
		}

		public int CompressedAudioStyle
		{
			get
			{
				return compressedAudioStyle;
			}
			set
			{
				compressedAudioStyle = value;
			}
		}

		public int IntervalOnSeconds
		{
			get
			{
				return intervalOnSeconds;
			}
			set
			{
				intervalOnSeconds = value;
			}
		}

		public int IntervalOffSeconds
		{
			get
			{
				return intervalOffSeconds;
			}
			set
			{
				intervalOffSeconds = value;
			}
		}

		public string TtsAudioClip
		{
			get
			{
				return ttsAudioClip;
			}
			set
			{
				ttsAudioClip = value;
			}
		}

		public int TtsAudioClipMilliseconds
		{
			get
			{
				return ttsAudioClipMilliseconds;
			}
			set
			{
				ttsAudioClipMilliseconds = value;
			}
		}

		public int TtsAudioClipSeconds
		{
			get
			{
				return (ttsAudioClipMilliseconds + 999) / 1000;
			}
			set
			{
				ttsAudioClipMilliseconds = value * 1000;
			}
		}
	}
}
