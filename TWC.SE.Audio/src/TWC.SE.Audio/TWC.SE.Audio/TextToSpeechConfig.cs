using System;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml;
using TWC.I2.Util;
using TWC.Util;
using TWC.Util.Logging;

namespace TWC.SE.Audio;

public class TextToSpeechConfig
{
	private class Rule
	{
		public int? VoiceId { get; private set; }

		public string From { get; private set; }

		public string To { get; private set; }

		private Regex _regex { get; set; }

		public static Rule FromXml(XmlElement ruleElement)
		{
			int? voiceId = null;
			string attribute = ruleElement.GetAttribute("voiceId");
			if (!string.IsNullOrEmpty(attribute))
			{
				if (!int.TryParse(attribute, out var result))
				{
					throw new Exception("Invalid voice id");
				}
				voiceId = result;
			}
			if (!(ruleElement.SelectSingleNode("From") is XmlElement { InnerText: var innerText }))
			{
				throw new Exception("Missing 'From' element");
			}
			if (string.IsNullOrEmpty(innerText))
			{
				throw new Exception("Empty 'From' element");
			}
			Regex regex = new Regex(innerText, RegexOptions.Compiled);
			XmlNode xmlNode = ruleElement.SelectSingleNode("To");
			string text = ((xmlNode == null) ? "" : xmlNode.InnerText);
			Rule rule = new Rule();
			rule.VoiceId = voiceId;
			rule.From = innerText;
			rule.To = text ?? "";
			rule._regex = regex;
			return rule;
		}

		public override string ToString()
		{
			return "TextToSpeechRules.Rule(From=" + From + ", To=" + To + ")";
		}

		public string Apply(string text)
		{
			return _regex.Replace(text, To);
		}
	}

	private const string CONFIG_FILENAME = "TextToSpeechConfig.xml";

	private string _configFullFileName;

	private DateTime _fileLastWriteTime;

	private List<Rule> _preRules;

	private List<Rule> _postRules;

	private static TextToSpeechConfig _config;

	private TextToSpeechConfig(string fileName, DateTime fileLastWriteTime)
	{
		_configFullFileName = fileName;
		_fileLastWriteTime = fileLastWriteTime;
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.Load(_configFullFileName);
		XmlElement documentElement = xmlDocument.DocumentElement;
		_preRules = new List<Rule>();
		IEnumerable<XmlElement> enumerable = XmlUtil.SelectElements(documentElement, "Rules/Pre/Rule");
		int num = 1;
		foreach (XmlElement item in enumerable)
		{
			try
			{
				Rule rule = Rule.FromXml(item);
				if (!rule.VoiceId.HasValue || rule.VoiceId.Value == Config.TextToSpeechVoiceId)
				{
					_preRules.Add(rule);
				}
			}
			catch (Exception ex)
			{
				Log.Warning("Pre rule #" + num + " could not be loaded:" + ex.Message);
			}
			num++;
		}
		_postRules = new List<Rule>();
		enumerable = XmlUtil.SelectElements(documentElement, "Rules/Post/Rule");
		num = 1;
		foreach (XmlElement item2 in enumerable)
		{
			try
			{
				Rule rule2 = Rule.FromXml(item2);
				if (!rule2.VoiceId.HasValue || rule2.VoiceId == Config.TextToSpeechVoiceId)
				{
					_postRules.Add(rule2);
				}
			}
			catch (Exception ex2)
			{
				Log.Warning("Post rule #" + num + " could not be loaded:" + ex2.Message);
			}
			num++;
		}
		if (_preRules.Count + _postRules.Count == 0)
		{
			Log.Error("No rules were loaded.");
		}
	}

	public override string ToString()
	{
		return "TextToSpeechConfig(_preRules=" + _preRules.Count + ", postRules=" + _postRules.Count + ")";
	}

	public string ApplyRules(string text)
	{
		if (text == null)
		{
			return null;
		}
		Log.Debug("Converting text to speech: original='" + text + "'");
		try
		{
			foreach (Rule preRule in _preRules)
			{
				text = preRule.Apply(text);
			}
			Log.Debug("Converting text to speech: after pre='" + text + "'");
			text = text.ToLower();
			foreach (Rule postRule in _postRules)
			{
				text = postRule.Apply(text);
			}
			Log.Debug("Converting text to speech: after post='" + text + "'");
		}
		catch (Exception ex)
		{
			Log.Error("Error applying TTS rule: " + ex.ToString());
		}
		return text;
	}

	public static TextToSpeechConfig GetConfiguration()
	{
		try
		{
			string text = Path.Combine(Config.ManagedConfigRoot, "TextToSpeechConfig.xml");
			if (!File.Exists(text))
			{
				throw new FileNotFoundException("Missing TextToSpeechConfig.xml", text);
			}
			DateTime lastWriteTime = File.GetLastWriteTime(text);
			if (_config == null || lastWriteTime != _config._fileLastWriteTime)
			{
				TextToSpeechConfig config = new TextToSpeechConfig(text, lastWriteTime);
				_config = config;
			}
		}
		catch (Exception ex)
		{
			Log.Error(ex.ToString());
		}
		return _config;
	}
}
