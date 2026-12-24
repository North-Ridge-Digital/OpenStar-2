using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.ServiceModel.Syndication;
using System.Xml;
using System;
using TWC.Util.Logging;

namespace TWC.I2.MsgFeeder
{
	public class TWCSyndicationFeed
	{
		public string feedDir { get; set; }

		public string feedType { get; set; }

		private int addFeedItems(SyndicationFeed atomFeed, SyndicationPerson twcStarserv, List<SyndicationItem> items, DirectoryInfo dir)
		{
			int lastItemsCount = items.Count;
			foreach (FileInfo file in from f in dir.GetFiles()
				orderby f.LastWriteTime
				select f)
			{
				file.LastAccessTime = DateTime.Now;
				XmlDocument doc = new XmlDocument();
				doc.PreserveWhitespace = false;
				doc.Load(file.FullName);
				XmlElement root = doc.DocumentElement;
				XmlNodeList nodes = root.SelectNodes("*");
				Log.Info("TWCSyndicationFeed - Serving message: " + file.FullName);
				foreach (XmlNode node in nodes)
				{
					string itemId = null;
					string locKey = node.Attributes["locationKey"].Value;
					if (feedType == "BERecord" || feedType == "BEUrgent")
					{
						itemId = MsgFeederInterestList.GetAlertId(node);
					}
					else if (feedType == "TropicalAdvisory")
					{
						XmlNodeList subNodes = node.SelectNodes("advisoryinfo/advisoryinfo");
						foreach (XmlNode subNode in subNodes)
						{
							itemId = MsgFeederInterestList.GetTropicalId(subNode);
							if (!string.IsNullOrEmpty(itemId))
							{
								break;
							}
						}
					}
					else
					{
						itemId = MsgFeederInterestList.GetICAO(locKey);
					}
					if (string.IsNullOrEmpty(itemId))
					{
						continue;
					}
					SyndicationItem item = new SyndicationItem();
					bool addItem = true;
					item.Id = atomFeed.Id + itemId;
					item.Title = SyndicationContent.CreatePlaintextContent(feedType + ": " + itemId);
					item.Summary = SyndicationContent.CreatePlaintextContent(locKey);
					item.Authors.Add(twcStarserv);
					item.PublishDate = new DateTimeOffset(DateTime.Today);
					item.LastUpdatedTime = file.LastWriteTime;
					item.Content = new TextSyndicationContent(node.OuterXml, TextSyndicationContentKind.XHtml);
					if (node.SelectSingleNode("BEHdr/bEvent/eSgnfcnc") != null && node.SelectSingleNode("BEHdr/bEvent/eSgnfcnc").InnerText == "A")
					{
						XmlDocument tempNodeXmlDoc = new XmlDocument();
						XmlNode tempNode = tempNodeXmlDoc.CreateElement("Data");
						tempNode.InnerXml = node.OuterXml;
						XmlNode tempbLocCd = tempNode.SelectSingleNode("BERecord/BEHdr/bLocations/bLocCd");
						tempbLocCd.ParentNode.RemoveChild(tempbLocCd);
						item.Content = new TextSyndicationContent(tempNode.InnerXml, TextSyndicationContentKind.XHtml);
					}
					if (feedType == "BERecord" || feedType == "BEUrgent")
					{
						foreach (SyndicationItem feedItem in items)
						{
							if (!feedItem.Id.Contains(itemId))
							{
								continue;
							}
							bool addbLocations = true;
							feedItem.LastUpdatedTime = file.LastWriteTime;
							XmlDocument feedItemContent = new XmlDocument();
							TextSyndicationContent tsc = (TextSyndicationContent)feedItem.Content;
							feedItemContent.InnerXml = tsc.Text;
							XmlNode feedBEHdr = feedItemContent.SelectSingleNode("BERecord/BEHdr");
							XmlNode feedLastbLocations = feedItemContent.SelectSingleNode("BERecord/BEHdr/bLocations[last()]");
							XmlNode feedeSgnfcnc = feedItemContent.SelectSingleNode("BERecord/BEHdr/bEvent/eSgnfcnc");
							XmlNode itembLocations = feedItemContent.CreateElement("bLocations");
							itembLocations.InnerXml = node.SelectSingleNode("BEHdr/bLocations").InnerXml;
							if (feedeSgnfcnc.InnerText == "A")
							{
								XmlNode itembLocCd = itembLocations.SelectSingleNode("bLocCd");
								itembLocations.RemoveChild(itembLocCd);
								XmlNodeList feedbStCdList = feedItemContent.SelectNodes("BERecord/BEHdr/bLocations/bStCd");
								foreach (XmlNode feedbStCd in feedbStCdList)
								{
									if (feedbStCd.InnerText == itembLocations.SelectSingleNode("bStCd").InnerText)
									{
										addbLocations = false;
										break;
									}
								}
							}
							if (addbLocations)
							{
								bool insertNode = false;
								XmlNodeList feedbLocationsList = feedItemContent.SelectNodes("BERecord/BEHdr/bLocations");
								foreach (XmlNode feedbLocations in feedbLocationsList)
								{
									if (string.CompareOrdinal(itembLocations.SelectSingleNode("bStCd").InnerText, feedbLocations.SelectSingleNode("bStCd").InnerText) < 0 || (string.CompareOrdinal(itembLocations.SelectSingleNode("bStCd").InnerText, feedbLocations.SelectSingleNode("bStCd").InnerText) == 0 && string.CompareOrdinal(itembLocations.SelectSingleNode("bLocCd").Attributes["bLoc"].Value, feedbLocations.SelectSingleNode("bLocCd").Attributes["bLoc"].Value) <= 0))
									{
										feedBEHdr.InsertBefore(itembLocations, feedbLocations);
										insertNode = true;
										break;
									}
								}
								if (!insertNode)
								{
									feedBEHdr.InsertAfter(itembLocations, feedLastbLocations);
								}
								feedItem.Content = new TextSyndicationContent(feedItemContent.OuterXml, TextSyndicationContentKind.XHtml);
							}
							addItem = false;
						}
					}
					if (feedType == "TropicalAdvisory")
					{
						XmlDocument tropicalNodeXmlDoc = new XmlDocument();
						XmlNode tropicalNode = tropicalNodeXmlDoc.CreateElement("TropicalNode");
						tropicalNode.InnerXml = node.OuterXml;
						XmlNodeList advisoryinfoNodes = tropicalNode.SelectNodes("TropicalAdvisory/advisoryinfo/advisoryinfo");
						foreach (XmlNode advisoryinfoNode in advisoryinfoNodes)
						{
							string advisoryinfoItemId = MsgFeederInterestList.GetTropicalId(advisoryinfoNode);
							if (string.IsNullOrEmpty(advisoryinfoItemId))
							{
								advisoryinfoNode.ParentNode.RemoveChild(advisoryinfoNode);
								Log.Debug("Removed the unused advisoryinfo: " + itemId + ", pil: " + advisoryinfoNode.SelectSingleNode("pil").InnerText);
							}
						}
						item.Content = new TextSyndicationContent(tropicalNode.InnerXml, TextSyndicationContentKind.XHtml);
					}
					if (addItem)
					{
						items.Add(item);
						Log.Debug("TWCSyndicationFeed - Processing message: " + file.FullName + ", adding item... id: " + item.Id + ", summary: " + item.Summary.Text + ", updated: " + item.LastUpdatedTime.ToUniversalTime().ToString());
					}
				}
			}
			return items.Count - lastItemsCount;
		}

		public Atom10FeedFormatter GetAtomFeed()
		{
			Atom10FeedFormatter atomFormatter = new Atom10FeedFormatter();
			try
			{
				DirectoryInfo directory = new DirectoryInfo(feedDir);
				FileInfo[] files = directory.GetFiles();
				FileInfo lastMovedInFile = null;
				if (files.Count() > 0)
				{
					lastMovedInFile = files.OrderByDescending((FileInfo f) => f.LastWriteTime).First();
				}
				SyndicationFeed atomFeed = new SyndicationFeed();
				atomFeed.Id = feedType;
				atomFeed.Title = new TextSyndicationContent(feedType);
				SyndicationPerson twcStarserv = new SyndicationPerson("", "I2STV MsgFeeder", "");
				atomFeed.Authors.Add(twcStarserv);
				atomFeed.Links.Add(new SyndicationLink(new Uri($"http://localhost:8000/MsgFeederWCFService/GetFeed?feedType={feedType}")));
				atomFeed.LastUpdatedTime = lastMovedInFile?.LastWriteTime ?? DateTime.Now.AddHours(-26.0);
				List<SyndicationItem> items = new List<SyndicationItem>();
				addFeedItems(atomFeed, twcStarserv, items, directory);
				if (feedType == "BEUrgent")
				{
					string BERecordDir = directory.FullName + "..\\BERecord";
					DirectoryInfo BERecordDirInfo = new DirectoryInfo(BERecordDir);
					if (BERecordDirInfo.Exists)
					{
						int addedItemsCount = addFeedItems(atomFeed, twcStarserv, items, BERecordDirInfo);
						if (addedItemsCount > 0)
						{
							FileInfo lastMovedInFileBERecord = null;
							FileInfo[] BEFiles = BERecordDirInfo.GetFiles();
							if (BEFiles.Count() > 0)
							{
								lastMovedInFileBERecord = BEFiles.OrderByDescending((FileInfo f) => f.LastWriteTime).First();
							}
							if (lastMovedInFileBERecord != null && lastMovedInFileBERecord.LastWriteTime > atomFeed.LastUpdatedTime)
							{
								atomFeed.LastUpdatedTime = lastMovedInFileBERecord.LastWriteTime;
							}
						}
					}
				}
				atomFeed.Items = items;
				atomFormatter = new Atom10FeedFormatter(atomFeed);
			}
			catch (Exception ex)
			{
				Log.Error("TWCSyndicationFeed - Syndication Exception: {0}", ex.Message);
			}
			return atomFormatter;
		}
	}
}
