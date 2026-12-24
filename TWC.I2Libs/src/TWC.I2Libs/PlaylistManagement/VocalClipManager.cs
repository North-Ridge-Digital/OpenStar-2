using System.Collections.Generic;
using System.IO;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.SE.Audio;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.PlaylistManagement
{
	public class VocalClipManager
	{
		private string clipsDir;

		public VocalClipManager()
		{
			clipsDir = Path.Combine(Config.VolatileRoot, "VocalClips");
		}

		public XmlDocument GetAndBuildAudio(string recType, string key, DataAccessLayer dal)
		{
			try
			{
				string vsfFile = string.Format("{0}/{1}.xml", Path.Combine(Config.DataCutsRoot, "VocalSequence"), recType);
				if (!File.Exists(vsfFile))
				{
					return null;
				}
				VocalSequence vs = SETools.DeserializeObject<VocalSequence>(vsfFile);
				vs.SortVocalClips();
				XmlDocument srcDoc = dal.Get(vs.SrcRec, key);
				if (srcDoc != null)
				{
					XmlElement srcRoot = srcDoc.DocumentElement;
					XmlElement destRoot = null;
					using (DataAccessLayer tempDal = new DataAccessLayer())
					{
						XmlDocument destDoc = tempDal.Get(vs.DstRec, key);
						if (destDoc != null)
						{
							destRoot = destDoc.DocumentElement;
						}
					}
					if (NeedToDelete(srcRoot))
					{
						dal.Delete(vs.DstRec, key);
					}
					else if (NeedToGenerate(srcRoot, destRoot))
					{
						GenerateVocalClips(vs, key, dal, srcRoot);
					}
					return dal.Get(recType, key);
				}
				dal.Delete(vs.DstRec, key);
				return null;
			}
			catch (Exception ex)
			{
				Log.Error(ex.Message);
			}
			return null;
		}

		private bool NeedToDelete(XmlElement srcRoot)
		{
			if (srcRoot == null)
			{
				return true;
			}
			XmlNode srcVocalCode = srcRoot.SelectSingleNode("vocalCd");
			if (srcVocalCode == null || string.IsNullOrEmpty(srcVocalCode.InnerText))
			{
				return true;
			}
			XmlNode srcProcTm = srcRoot.SelectSingleNode("procTm");
			if (srcProcTm == null || string.IsNullOrEmpty(srcProcTm.InnerText))
			{
				return true;
			}
			return false;
		}

		private bool NeedToGenerate(XmlElement srcRoot, XmlElement destRoot)
		{
			if (srcRoot == null || destRoot == null)
			{
				return true;
			}
			XmlNode srcVocalCode = srcRoot.SelectSingleNode("vocalCd");
			XmlNode destVocalCode = destRoot.SelectSingleNode("vocalCd");
			if (srcVocalCode == null || destVocalCode == null || srcVocalCode.InnerText != destVocalCode.InnerText)
			{
				return true;
			}
			XmlNode srcProcTm = srcRoot.SelectSingleNode("procTm");
			XmlNode destProcTm = destRoot.SelectSingleNode("procTm");
			if (srcProcTm == null || destProcTm == null || srcProcTm.InnerText != destProcTm.InnerText)
			{
				return true;
			}
			XmlNodeList clips = destRoot.SelectNodes("vocalClips/vocalClip");
			if (clips != null)
			{
				foreach (XmlNode clip in clips)
				{
					if (File.Exists(clip.InnerText))
					{
						File.SetLastAccessTime(clip.InnerText, DateTime.Now);
						continue;
					}
					return true;
				}
			}
			return false;
		}

		private void GenerateVocalClips(VocalSequence vs, string key, DataAccessLayer dal, XmlElement srcRoot)
		{
			XmlNodeList audioSeqs = srcRoot.SelectNodes("vocalSeq/audioSeq");
			XmlDocument vcrDoc = new XmlDocument();
			XmlNode root = vcrDoc.CreateElement(vs.DstRec);
			vcrDoc.AppendChild(root);
			XmlNode n = vcrDoc.CreateElement("key");
			n.InnerText = key;
			root.AppendChild(n);
			List<string> vocalElms = vs.VocalElements;
			foreach (string elm in vocalElms)
			{
				n = vcrDoc.ImportNode(srcRoot.SelectSingleNode(elm), deep: true);
				root.AppendChild(n);
			}
			n = vcrDoc.CreateElement("vocalClips");
			root.AppendChild(n);
			n = vcrDoc.CreateElement("audioClipGroups");
			root.AppendChild(n);
			AudioComposer ac = new AudioComposer();
			double lastBuiltLength = 0.0;
			string builtFileName = "";
			int index = 0;
			try
			{
				foreach (VocalClip vc in vs.VocalClips)
				{
					while (vs.ClipGroups.Count > 0)
					{
						if ((double)vc.MaxDuration < lastBuiltLength || lastBuiltLength == 0.0)
						{
							if (ClipGroupIsValid(vs.ClipGroups[0], vc, audioSeqs))
							{
								if (BuildVocalClip(ac, vc, vs.ClipGroups[0]))
								{
									builtFileName = (vc.OutFileName = Toolbox.GetTempFileName(clipsDir, "VocalClip", "." + vc.FileType));
									int ch = ac.MaxChannels;
									Log.Debug("MAXCHAN for all clips is {0}\n", ch);
									if (vc.FileType == "wav")
									{
										IAudioWriter aw = new WaveWriter(vc.OutFileName, 48000, 16, ch);
										ac.Produce(aw);
										vc.BuiltDuration = ac.TotalTime.TotalSeconds;
										vc.Group = vs.ClipGroups[0];
										vc.Index = index++;
										lastBuiltLength = vc.BuiltDuration;
										break;
									}
									throw new FormatException($"Unsupported Vocal Clip file type: {vc.FileType}");
								}
								vs.ClipGroups.Remove(vs.ClipGroups[0]);
							}
							else
							{
								vs.ClipGroups.Remove(vs.ClipGroups[0]);
							}
						}
						else if (lastBuiltLength > 0.0)
						{
							vc.OutFileName = builtFileName;
							vc.BuiltDuration = lastBuiltLength;
							vc.Group = vs.ClipGroups[0];
							vc.Index = index++;
							break;
						}
					}
				}
				WriteVocalClipRecords(vcrDoc, vs);
			}
			catch (Exception ex)
			{
				Log.Error(ex.Message);
			}
			dal.Store(vcrDoc);
		}

		private bool ClipGroupIsValid(ClipGroup group, VocalClip clip, XmlNodeList audioSeqs)
		{
			int order = 0;
			foreach (XmlNode n in audioSeqs)
			{
				ClipGroupEntry cge = group.FindEntry(n.Attributes["code"].Value);
				if (cge == null)
				{
					continue;
				}
				cge.FileNames.Clear();
				XmlNodeList xClipList = n.SelectNodes("audioClip");
				foreach (XmlNode xc in xClipList)
				{
					cge.FileNames.Add(Path.Combine(Config.VizAudioRoot, xc.Attributes["path"].Value));
				}
				cge.Order = order;
				order++;
			}
			return group.Valid();
		}

		private bool BuildVocalClip(AudioComposer ac, VocalClip clip, ClipGroup group)
		{
			ac.Clear();
			foreach (ClipGroupEntry entry in group.Entries)
			{
				foreach (string fileName in entry.FileNames)
				{
					ac.AddClip(fileName);
				}
				if (ac.TotalTime.TotalSeconds > (double)clip.MaxDuration)
				{
					return false;
				}
			}
			return ac.TotalTime.TotalSeconds > 0.0;
		}

		private void WriteVocalClipRecords(XmlDocument vcrDoc, VocalSequence vs)
		{
			XmlNode root = vcrDoc.DocumentElement;
			XmlNode cliproot = root.SelectSingleNode($"/{root.Name}/vocalClips");
			XmlNode grouproot = root.SelectSingleNode($"/{root.Name}/audioClipGroups");
			foreach (VocalClip vc in vs.VocalClips)
			{
				if (!(vc.BuiltDuration > 0.0) || vc.Group == null)
				{
					continue;
				}
				XmlNode node = vcrDoc.CreateElement("vocalClip");
				node.InnerText = vc.OutFileName;
				XmlAttribute attr = vcrDoc.CreateAttribute("index");
				attr.Value = vc.Index.ToString();
				node.Attributes.Append(attr);
				attr = vcrDoc.CreateAttribute("duration");
				attr.Value = $"{vc.BuiltDuration:N2}";
				node.Attributes.Append(attr);
				cliproot.AppendChild(node);
				node = vcrDoc.CreateElement("audioCodes");
				attr = vcrDoc.CreateAttribute("index");
				attr.Value = vc.Index.ToString();
				node.Attributes.Append(attr);
				foreach (ClipGroupEntry entry in vc.Group.Entries)
				{
					XmlNode cnode = vcrDoc.CreateElement("audioCode");
					cnode.InnerText = entry.Code;
					node.AppendChild(cnode);
				}
				grouproot.AppendChild(node);
			}
		}
	}
}
