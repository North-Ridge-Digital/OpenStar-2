using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml;
using System;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util.DataAccess
{
	public class AudioCodeParser
	{
		private class AudioClipConfig
		{
			public string Primary;

			public string Secondary;

			public string Dir;

			public string Mapping;
		}

		private static MachineConfigManager mcm = new MachineConfigManager();

		private XmlDocument doc;

		private XmlNode xVocalSeq;

		private static Regex codeValueRegex = new Regex("(?<Code>[a-zA-Z]+)(?<Value>-?[0-9]+)", RegexOptions.Compiled);

		private static FileObjectCache<Dictionary<string, AudioClipConfig>> audioConfigCache = new FileObjectCache<Dictionary<string, AudioClipConfig>>(AudioClipConfigLoader);

		private static FileObjectCache<Dictionary<string, string>> audioMappingTableCache = new FileObjectCache<Dictionary<string, string>>(AudioMappingTableLoader);

		public AudioCodeParser(XmlDocument xDoc, XmlNode xVocalSeq)
		{
			doc = xDoc;
			this.xVocalSeq = xVocalSeq;
		}

		public void CreateAudioSeqFromVocalCode(string vocalCd)
		{
			if (vocalCd == null)
			{
				return;
			}
			string[] codeSets = vocalCd.Split(new char[1] { ':' }, StringSplitOptions.RemoveEmptyEntries);
			string[] array = codeSets;
			foreach (string codeSet in array)
			{
				XmlNode xAudioSeq = doc.CreateElement("audioSeq");
				MatchCollection matches = codeValueRegex.Matches(codeSet);
				string primaryCode = string.Empty;
				string derivedPrimaryCode = string.Empty;
				string primaryValue = string.Empty;
				int resolvedMatchesCounter = 0;
				for (int j = 0; j < matches.Count; j++)
				{
					string code = matches[j].Groups["Code"].Value;
					string value = matches[j].Groups["Value"].Value;
					if (j == 0)
					{
						primaryCode = (derivedPrimaryCode = code);
						primaryValue = value;
						XmlAttribute xCode = doc.CreateAttribute("code");
						xCode.Value = code;
						xAudioSeq.Attributes.Append(xCode);
						continue;
					}
					derivedPrimaryCode = derivedPrimaryCode + "-" + code;
					string path = GetAudioClipPath(matches[0].Groups["Code"].Value, code, value);
					if (!string.IsNullOrEmpty(path))
					{
						AddAudioClip(xAudioSeq, path, isPrimary: false);
						resolvedMatchesCounter++;
					}
				}
				string primaryPath = GetAudioClipPath(derivedPrimaryCode, "", primaryValue);
				if (primaryPath != null)
				{
					resolvedMatchesCounter++;
					if (resolvedMatchesCounter == matches.Count)
					{
						AddAudioClip(xAudioSeq, primaryPath, isPrimary: true);
						xVocalSeq.AppendChild(xAudioSeq);
					}
					else
					{
						Log.Error("The following audio sequence '{0}' could not be resolved because at least one of the secondary codes was invalid.Check AudioClipConfig.xml file and related mapping files.", codeSet);
					}
					continue;
				}
				primaryPath = GetAudioClipPath(primaryCode, "", primaryValue);
				if (primaryPath != null)
				{
					Log.Warning("Full code could not be resolved for the '{0}' audio sequence. Falling back to primary code '{1}' only.", codeSet, primaryCode);
					xAudioSeq.RemoveAll();
					XmlAttribute xCode2 = doc.CreateAttribute("code");
					xCode2.Value = primaryCode;
					xAudioSeq.Attributes.Append(xCode2);
					AddAudioClip(xAudioSeq, primaryPath, isPrimary: true);
					xVocalSeq.AppendChild(xAudioSeq);
				}
			}
		}

		public void AddSimpleAudioSeq(string code, string clipPath)
		{
			XmlNode xAudioSeq = doc.CreateElement("audioSeq");
			xVocalSeq.AppendChild(xAudioSeq);
			XmlAttribute xCode = doc.CreateAttribute("code");
			xCode.Value = code;
			xAudioSeq.Attributes.Append(xCode);
			XmlNode xAudioClip = doc.CreateElement("audioClip");
			xAudioSeq.AppendChild(xAudioClip);
			XmlAttribute xClipPath = doc.CreateAttribute("path");
			xClipPath.Value = clipPath;
			xAudioClip.Attributes.Append(xClipPath);
		}

		private XmlNode AddAudioClip(XmlNode xAudioSeq, string clipPath, bool isPrimary)
		{
			XmlNode xAudioClip = doc.CreateElement("audioClip");
			if (clipPath != null)
			{
				AddAudioClipPath(xAudioClip, clipPath);
			}
			if (isPrimary)
			{
				xAudioSeq.InsertBefore(xAudioClip, xAudioSeq.FirstChild);
			}
			else
			{
				xAudioSeq.AppendChild(xAudioClip);
			}
			return xAudioClip;
		}

		private void AddAudioClipPath(XmlNode xAudioClip, string clipPath)
		{
			XmlAttribute xClipPath = doc.CreateAttribute("path");
			xClipPath.Value = clipPath;
			xAudioClip.Attributes.Append(xClipPath);
		}

		private string GetAudioClipPath(string primaryCode, string secondaryCode, string value)
		{
			string clipPath = null;
			string configFile = Path.Combine(Config.AudioConfigRoot, "AudioClipConfig.xml");
			Dictionary<string, AudioClipConfig> audioClipConfig = audioConfigCache.Get(configFile);
			_ = $"AudioClipConfig/Entry[@primary='{primaryCode}' and @secondary='{secondaryCode}']";
			audioClipConfig.TryGetValue(GetAudioClipConfigKey(primaryCode, secondaryCode), out var configEntry);
			if (configEntry != null)
			{
				string dir = configEntry.Dir;
				string mapping = configEntry.Mapping;
				configFile = Path.Combine(Config.AudioConfigRoot, mapping);
				Dictionary<string, string> audioMappingTable = audioMappingTableCache.Get(configFile);
				if (audioMappingTable != null)
				{
					audioMappingTable.TryGetValue(value, out var audioFile);
					if (audioFile != null)
					{
						clipPath = Path.Combine(dir, audioFile);
					}
				}
				else
				{
					Log.Error("AudioMappingTable '{0}' file corresponding to primary code '{1}' and secondary code '{2}' is missing.", mapping, primaryCode, secondaryCode);
				}
			}
			if (clipPath != null && CheckForDomesticSDFlag())
			{
				return clipPath.Replace("domestic/", "domesticSD/");
			}
			return clipPath;
		}

		private bool CheckForDomesticSDFlag()
		{
			foreach (string flag in mcm.GetFlags())
			{
				if (flag.ToLower() == "domestic_sd_universe")
				{
					return true;
				}
			}
			return false;
		}

		private static Dictionary<string, AudioClipConfig> AudioClipConfigLoader(string configFile)
		{
			Dictionary<string, AudioClipConfig> audioClipConfig = null;
			if (File.Exists(configFile))
			{
				XmlDocument doc = SETools.LoadXmlDocument(configFile, new string[2]
				{
					Path.Combine(Config.XmlSchemaRoot, "AudioConfig.xsd"),
					Path.Combine(Config.XmlSchemaRoot, "AudioMapping.xsd")
				});
				audioClipConfig = new Dictionary<string, AudioClipConfig>();
				foreach (XmlNode entry in doc.SelectNodes("AudioClipConfig/Entry"))
				{
					AudioClipConfig config = new AudioClipConfig();
					config.Primary = entry.Attributes["primary"].Value;
					config.Secondary = entry.Attributes["secondary"].Value;
					config.Dir = entry.Attributes["dir"].Value;
					config.Mapping = entry.Attributes["mapping"].Value;
					string key = GetAudioClipConfigKey(config.Primary, config.Secondary);
					audioClipConfig[key] = config;
				}
			}
			return audioClipConfig;
		}

		private static string GetAudioClipConfigKey(string primary, string secondary)
		{
			return primary + "$$$" + secondary;
		}

		private static Dictionary<string, string> AudioMappingTableLoader(string configFile)
		{
			Dictionary<string, string> table = null;
			if (File.Exists(configFile))
			{
				XmlDocument doc = SETools.LoadXmlDocument(configFile, new string[2]
				{
					Path.Combine(Config.XmlSchemaRoot, "AudioConfig.xsd"),
					Path.Combine(Config.XmlSchemaRoot, "AudioMapping.xsd")
				});
				table = new Dictionary<string, string>();
				foreach (XmlNode entry in doc.SelectNodes("AudioMappingTable/Entry"))
				{
					table[entry.Attributes["key"].Value] = entry.Attributes["value"].Value;
				}
			}
			return table;
		}
	}
}
