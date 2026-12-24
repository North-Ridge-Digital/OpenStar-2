using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml.Serialization;
using System.Xml.Xsl;
using System.Xml;
using System;
using TWC.I2.Rulesets;
using TWC.I2.Util.DataAccess.DalStore;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.PlaylistManagement
{
	public class DynamicPlaylistEngine : IDynamicPlaylistEngine
	{
		public struct DisplayBucketEntry
		{
			public int displayOrder;

			public string displayName;
		}

		public struct DisplayIconEntry
		{
			public string displayIcon;
		}

		private class OrderAndNameComparer : IComparer<Product>
		{
			public virtual int Compare(Product x, Product y)
			{
				if (x.BucketOrder < y.BucketOrder)
				{
					return -1;
				}
				if (x.BucketOrder == y.BucketOrder)
				{
					if (x.PlProps.DisplayOrder < y.PlProps.DisplayOrder)
					{
						return -1;
					}
					if (x.PlProps.DisplayOrder == y.PlProps.DisplayOrder)
					{
						return string.Compare(x.Name, y.Name);
					}
					return 1;
				}
				return 1;
			}
		}

		private class FinalPlaylistOrderComparer : OrderAndNameComparer
		{
			public override int Compare(Product x, Product y)
			{
				if (x.Iteration < y.Iteration)
				{
					return -1;
				}
				if (x.Iteration == y.Iteration)
				{
					return base.Compare(x, y);
				}
				return 1;
			}
		}

		private class PriorityComparer : OrderAndNameComparer
		{
			public override int Compare(Product x, Product y)
			{
				if (x.Iteration > y.Iteration)
				{
					return -1;
				}
				if (x.Iteration == y.Iteration)
				{
					if (x.PlProps.Priority < y.PlProps.Priority)
					{
						return -1;
					}
					if (x.PlProps.Priority == y.PlProps.Priority)
					{
						return base.Compare(x, y);
					}
					return 1;
				}
				return 1;
			}
		}

		public PlaylistInfo BuildPlaylist(PlaylistParameters playlistParameters, IEnumerable<string> prodDirs, bool canRepeatProducts, DataAccessLayer dal)
		{
			List<string> bucketList = new List<string>();
			List<string> iconList = new List<string>();
			return BuildPlaylist(playlistParameters, prodDirs, bucketList, iconList, canRepeatProducts, dal, new Dictionary<string, DataRef>());
		}

		public PlaylistInfo BuildPlaylist(PlaylistParameters playlistParameters, IEnumerable<string> prodDirs, IEnumerable<string> bucketList, IEnumerable<string> iconList, bool canRepeatProducts, DataAccessLayer dal, Dictionary<string, DataRef> mapDict)
		{
			XmlDocument playlist = new XmlDocument();
			if (playlistParameters.ReloadAndRepeat)
			{
				if (playlistParameters.Iteration == 0)
				{
					EventDataRecord.SeedOnDemandEventRotations();
				}
				dal.Clear();
			}
			List<Product> products = GetAvailableProducts(prodDirs, bucketList, iconList, dal);
			playlist = GeneratePlaylist(playlistParameters, canRepeatProducts, products, mapDict, out var curProds);
			if (playlist == null)
			{
				return null;
			}
			return new PlaylistInfo(playlist, playlistParameters.Duration, playlistParameters.ActualDuration, playlistParameters.ReloadAndRepeat, curProds);
		}

		public List<Product> GetAvailableProducts(IEnumerable<string> prodDirs, IEnumerable<string> bucketList, IEnumerable<string> iconList, DataAccessLayer dal)
		{
			List<Product> products = new List<Product>();
			Dictionary<string, DisplayBucketEntry> bucketDict = new Dictionary<string, DisplayBucketEntry>();
			BuildBucketEntries(bucketList, bucketDict);
			Dictionary<string, DisplayIconEntry> iconDict = new Dictionary<string, DisplayIconEntry>();
			BuildIconEntries(iconList, iconDict);
			IDictionary<string, string> dataViewTimes = DataViewTimes.BuildDataViewTimes();
			foreach (string prodDir in prodDirs)
			{
				string productDirectory = Config.GetProductDir(prodDir);
				IList<ProductDef> productDefs = LoadProductDefinitions(productDirectory);
				foreach (ProductDef p in productDefs)
				{
					try
					{
						if (!File.Exists(Path.Combine(Config.VizSceneRoot, p.ScenePath) + ".peak") || !File.Exists(Path.Combine(Config.VizSceneRoot, p.ScenePath) + "_SceneLayout.xml") || !File.Exists(Path.Combine(Config.VizSceneRoot, p.ScenePath) + "_SceneRefs.xml"))
						{
							Log.Error("DynamicPlaylistEngine skipping product ('{0}/{1}') - missing one or more viz files", productDirectory, p.Name);
							continue;
						}
						IList<string> configFiles = new List<string>();
						configFiles.Add(productDirectory + "\\" + p.Name + "_DfltCfg.xml");
						configFiles.Add(productDirectory + "\\" + p.Name + "_Cfg.xml");
						p.Config = ProductConfig.LoadConfig(configFiles, dataViewTimes, dal);
						LoadData(p.Config, p.RuleDataRefs, dal);
						PlaylistProperties pp = RunRules(p);
						if (pp != null && pp.Active)
						{
							if (pp.Min <= pp.Max)
							{
								AddProduct(p, pp, dal, products, bucketDict, iconDict);
							}
							else
							{
								Log.Error($"DynamicPlaylistEngine error loading product('{p.Name}') - Min '{pp.Min}' greater than Max '{pp.Max}')");
							}
						}
					}
					catch (Exception ex)
					{
						if (ex.Message.ToLower() != "no default config found")
						{
							Log.Error("DynamicPlaylistEngine error loading product ('{0}') - {1}:\n{2}", p.Name, ex.Message, ex);
						}
					}
				}
			}
			products.Sort(prioritySorter);
			return products;
		}

		public XmlDocument ConvertPlaylistToXml(IEnumerable<Product> products)
		{
			XmlDocument result = new XmlDocument();
			Dictionary<string, DataRef> mapDict = new Dictionary<string, DataRef>();
			XmlElement wNode = result.CreateElement("Window");
			result.AppendChild(wNode);
			XmlElement scenesNode = result.CreateElement("Scenes");
			wNode.AppendChild(scenesNode);
			XmlElement seqNode = result.CreateElement("SceneSequence");
			wNode.AppendChild(seqNode);
			List<int> ids = new List<int>();
			foreach (Product product in products)
			{
				if (!ids.Contains(product.Config.ID))
				{
					ids.Add(product.Config.ID);
					XmlElement sceneNode = result.CreateElement("Scene");
					scenesNode.AppendChild(sceneNode);
					sceneNode.SetAttribute("id", $"{product.Config.ID}");
					sceneNode.SetAttribute("path", product.ScenePath);
					sceneNode.SetAttribute("name", product.DisplayName);
					sceneNode.SetAttribute("displayBucket", product.PlProps.DisplayBucket);
					sceneNode.SetAttribute("displayIcon", product.PlProps.DisplayIcon);
					XmlElement refsNode = result.CreateElement("Refs");
					sceneNode.AppendChild(refsNode);
					foreach (DataRef sceneData in product.SceneDataRefs)
					{
						if (sceneData.Data != null)
						{
							XmlElement refNode = result.CreateElement("Ref");
							refsNode.AppendChild(refNode);
							refNode.SetAttribute("name", sceneData.Name);
							refNode.SetAttribute("type", sceneData.DataType);
							refNode.SetAttribute("resolvedKey", sceneData.ResolvedKey);
							if (!string.IsNullOrEmpty(sceneData.Template))
							{
								refNode.SetAttribute("template", sceneData.Template);
							}
							XmlNode node = result.ImportNode(sceneData.Data.DocumentElement, deep: true);
							refNode.AppendChild(node);
							if (sceneData.DataType == "LocalImageSequence" && !mapDict.ContainsKey(sceneData.ResolvedKey))
							{
								mapDict.Add(sceneData.ResolvedKey, sceneData);
							}
						}
					}
				}
				XmlElement sseNode = result.CreateElement("SceneRef");
				seqNode.AppendChild(sseNode);
				sseNode.SetAttribute("sceneId", $"{product.Config.ID}");
				sseNode.SetAttribute("duration", $"{product.Duration}");
			}
			if (mapDict.Count > 0)
			{
				ImageCutter.CutImages(mapDict);
			}
			else
			{
				Log.Debug("ConvertPlaylistToXml() No images to verify/cut.");
			}
			return result;
		}

		public Playlist BuildAirCheckPlaylist(string prodDir, string prodName, DataAccessLayer dal)
		{
			List<Product> products = new List<Product>();
			string productDirectory = Config.GetProductDir(prodDir);
			Playlist pl = new Playlist();
			ProductDef pd = LoadProductDefinition(productDirectory + "/" + prodName + ".xml");
			IDictionary<string, string> dataViewTimes = DataViewTimes.BuildDataViewTimes();
			IList<string> configFiles = new List<string>();
			configFiles.Add(productDirectory + "\\" + prodName + "_DfltCfg.xml");
			configFiles.Add(productDirectory + "\\" + prodName + "_Cfg.xml");
			pd.Config = ProductConfig.LoadConfig(configFiles, dataViewTimes, dal);
			Dictionary<string, DisplayBucketEntry> bucketDict = new Dictionary<string, DisplayBucketEntry>();
			Dictionary<string, DisplayIconEntry> iconDict = new Dictionary<string, DisplayIconEntry>();
			PlaylistProperties props = new PlaylistProperties();
			AddProduct(pd, props, dal, products, bucketDict, iconDict);
			foreach (Product prod in products)
			{
				prod.Duration = -1L;
			}
			pl.Products.AddRange(products);
			return pl;
		}

		private IList<ProductDef> LoadProductDefinitions(string prodDir)
		{
			IList<ProductDef> productDefs = new List<ProductDef>();
			if (Directory.Exists(prodDir))
			{
				List<string> files = new List<string>(Directory.GetFiles(prodDir));
				files = files.FindAll((string s) => configRegex.Match(s).Length != 0);
				foreach (string f in files)
				{
					try
					{
						ProductDef p = LoadProductDefinition(f);
						if (p != null)
						{
							productDefs.Add(p);
						}
					}
					catch (Exception ex)
					{
						Log.Error($"DynamicPlaylistEngine error loading product definition ('{GetProductName(f)}') - {ex.Message}\n{ex.ToString()}", ex);
					}
				}
			}
			else
			{
				Log.Warning("Non-existent product directory '{0}'", prodDir);
			}
			return productDefs;
		}

		private static List<T> RemoveDuplicates<T>(List<T> l)
		{
			List<T> res = new List<T>(l.Count);
			foreach (T t in l)
			{
				if (!res.Contains(t))
				{
					res.Add(t);
				}
			}
			return res;
		}

		private ProductDef LoadProductDefinition(string productPath)
		{
			XmlDocument prodDoc = SETools.LoadXmlDocument(productPath, xsds);
			XmlSerializer xs = new XmlSerializer(typeof(ProductDef));
			XmlNodeReader nr = new XmlNodeReader(prodDoc.SelectSingleNode("Product"));
			ProductDef p = (ProductDef)xs.Deserialize(nr);
			p.RuleDataRefs = DeserializeDataRefs(prodDoc.SelectNodes("Product/Ruleset/DataRefs/Ref"));
			p.Name = GetProductName(productPath);
			p.Ruleset = XmlParser.parseRulesetXmlDoc(prodDoc, "PlaylistProps", PlaylistProperties.Parse);
			return p;
		}

		private string GetProductName(string productPath)
		{
			string pName = Path.GetFileName(productPath);
			int pos = pName.IndexOf('.');
			if (pos != -1)
			{
				pName = pName.Substring(0, pos);
			}
			return pName;
		}

		private List<DataRef> DeserializeDataRefs(XmlNodeList refs)
		{
			List<DataRef> results = new List<DataRef>();
			foreach (XmlNode n in refs)
			{
				results.Add(DataRef.CreateFromNode(n));
			}
			return results;
		}

		private void LoadData(ProductConfig config, List<DataRef> dr, DataAccessLayer dal)
		{
			List<DataRef> templateAdditions = new List<DataRef>();
			List<DataRef> templateDeletions = new List<DataRef>();
			foreach (DataRef d in dr)
			{
				if (string.IsNullOrEmpty(d.Template))
				{
					config.LoadData(d, dal);
					continue;
				}
				try
				{
					int i = 0;
					templateDeletions.Add(d);
					while (true)
					{
						DataRef newDR = new DataRef();
						newDR.Name = d.Name;
						if (string.IsNullOrEmpty(d.Key))
						{
							newDR.Key = i.ToString();
							newDR.AllFieldsRequired = true;
						}
						else
						{
							newDR.Key = d.Key.Substring(0, d.Key.Length - 1) + "_" + i + "}";
						}
						newDR.DataType = d.DataType;
						newDR.Template = d.Template;
						newDR.NoLookupRequired = d.NoLookupRequired;
						config.LoadData(newDR, dal);
						if (!newDR.AllFieldsRequired || newDR.Data != null)
						{
							templateAdditions.Add(newDR);
							i++;
							continue;
						}
						break;
					}
				}
				catch (PlaylistManagementException)
				{
				}
			}
			if (templateAdditions.Count > 0)
			{
				dr.AddRange(templateAdditions);
			}
			foreach (DataRef d2 in templateDeletions)
			{
				dr.Remove(d2);
			}
		}

		private PlaylistProperties RunRules(ProductDef p)
		{
			Dictionary<string, XmlDocument> data = new Dictionary<string, XmlDocument>();
			foreach (DataRef dref in p.RuleDataRefs)
			{
				data[dref.Name] = dref.Data;
			}
			return p.Ruleset.Evaluate(data);
		}

		private void AddProduct(ProductDef p, PlaylistProperties pp, DataAccessLayer dal, List<Product> products, Dictionary<string, DisplayBucketEntry> bucketDict, Dictionary<string, DisplayIconEntry> iconDict)
		{
			Product prod = new Product();
			prod.Name = p.Name;
			string displayName = p.Config.FindKey("displayName");
			if (!string.IsNullOrEmpty(displayName))
			{
				prod.DisplayName = displayName;
			}
			prod.Duration = 0L;
			prod.ScenePath = p.ScenePath;
			prod.PlProps = pp;
			prod.Config = p.Config;
			if (bucketDict.ContainsKey(prod.PlProps.DisplayBucket))
			{
				string key = prod.PlProps.DisplayBucket;
				DisplayBucketEntry e = bucketDict[prod.PlProps.DisplayBucket];
				prod.BucketOrder = e.displayOrder;
				prod.PlProps.DisplayBucket = e.displayName;
				Log.Info("DynamicPlaylistEngine: Found '{0}' DISPLAY BUCKET BY KEY for product '{1}' in theme, display name={2}, displayOrder={3}", key, prod.Name, e.displayName, e.displayOrder);
			}
			else
			{
				if (!string.IsNullOrEmpty(prod.PlProps.DisplayBucket))
				{
					Log.Warning("DynamicPlaylistEngine - Cannot find '{0}' display bucket for product '{1}' in theme", prod.PlProps.DisplayBucket, prod.Name);
				}
				prod.PlProps.DisplayBucket = "";
			}
			if (iconDict.ContainsKey(prod.PlProps.DisplayIcon))
			{
				string key2 = prod.PlProps.DisplayIcon;
				DisplayIconEntry e2 = iconDict[prod.PlProps.DisplayIcon];
				prod.PlProps.DisplayIcon = e2.displayIcon;
				Log.Info("DynamicPlaylistEngine: Found '{0}' DISPLAY ICON BY KEY for product '{1}' in theme, display icon={2}", key2, prod.Name, e2.displayIcon);
			}
			else
			{
				if (!string.IsNullOrEmpty(prod.PlProps.DisplayIcon))
				{
					Log.Warning("DynamicPlaylistEngine - Cannot find '{0}' display icon for product '{1}' in theme", prod.PlProps.DisplayIcon, prod.Name);
				}
				prod.PlProps.DisplayIcon = "";
			}
			LoadSceneRefs(prod, dal);
			products.Add(prod);
		}

		private XmlDocument GeneratePlaylist(PlaylistParameters playlistParameters, bool canRepeatProducts, List<Product> products, Dictionary<string, DataRef> mapDict, out List<Product> curProds)
		{
			curProds = new List<Product>();
			int id = 1;
			foreach (Product p in products)
			{
				p.Config.ID = id;
				id++;
			}
			long currentDuration = 0L;
			currentDuration = ((!canRepeatProducts && !playlistParameters.ReloadAndRepeat) ? SeedProductList(playlistParameters, curProds, products) : SeedProductListWithRepeatingProducts(playlistParameters, curProds, products));
			if (playlistParameters.ReloadAndRepeat)
			{
				playlistParameters.ActualDuration = (int)currentDuration;
			}
			else if (currentDuration > playlistParameters.Duration)
			{
				currentDuration = RemoveTimeFromPlaylist(playlistParameters.Duration, currentDuration, curProds, useProductStep: true);
				if (currentDuration != playlistParameters.Duration)
				{
					currentDuration = ResetProductDurations(curProds);
					currentDuration = RemoveTimeFromPlaylist(playlistParameters.Duration, currentDuration, curProds, useProductStep: false);
				}
			}
			else if (currentDuration < playlistParameters.Duration)
			{
				curProds.Sort(prioritySorter);
				currentDuration = AddTimeToPlaylist(playlistParameters.Duration, currentDuration, curProds, useProductStep: true);
				if (currentDuration != playlistParameters.Duration)
				{
					currentDuration = ResetProductDurations(curProds);
					currentDuration = AddTimeToPlaylist(playlistParameters.Duration, currentDuration, curProds, useProductStep: false);
				}
			}
			if (playlistParameters.ReloadAndRepeat)
			{
				if (curProds.Count == 0)
				{
					return null;
				}
			}
			else if (currentDuration != playlistParameters.Duration)
			{
				throw new Exception("DynamicPlaylistEngine unable to build playlist at requested duration");
			}
			curProds.Sort(displaySorter);
			return ConvertPlaylistToXml(curProds, mapDict);
		}

		private XmlDocument ConvertPlaylistToXml(IEnumerable<Product> products, Dictionary<string, DataRef> mapDict)
		{
			XmlDocument result = new XmlDocument();
			XmlElement wNode = result.CreateElement("Window");
			result.AppendChild(wNode);
			XmlElement scenesNode = result.CreateElement("Scenes");
			wNode.AppendChild(scenesNode);
			XmlElement seqNode = result.CreateElement("SceneSequence");
			wNode.AppendChild(seqNode);
			List<int> ids = new List<int>();
			foreach (Product product in products)
			{
				if (!ids.Contains(product.Config.ID))
				{
					ids.Add(product.Config.ID);
					XmlElement sceneNode = result.CreateElement("Scene");
					scenesNode.AppendChild(sceneNode);
					sceneNode.SetAttribute("id", $"{product.Config.ID}");
					sceneNode.SetAttribute("path", product.ScenePath);
					sceneNode.SetAttribute("name", product.DisplayName);
					sceneNode.SetAttribute("displayBucket", product.PlProps.DisplayBucket);
					sceneNode.SetAttribute("displayIcon", product.PlProps.DisplayIcon);
					sceneNode.SetAttribute("hideInTransition", product.HideInTransition.ToString());
					XmlElement refsNode = result.CreateElement("Refs");
					sceneNode.AppendChild(refsNode);
					foreach (DataRef sceneData in product.SceneDataRefs)
					{
						if (sceneData.Data != null)
						{
							XmlElement refNode = result.CreateElement("Ref");
							refsNode.AppendChild(refNode);
							refNode.SetAttribute("name", sceneData.Name);
							refNode.SetAttribute("type", sceneData.DataType);
							refNode.SetAttribute("resolvedKey", sceneData.ResolvedKey);
							if (!string.IsNullOrEmpty(sceneData.Template))
							{
								refNode.SetAttribute("template", sceneData.Template);
							}
							XmlNode node = result.ImportNode(sceneData.Data.DocumentElement, deep: true);
							refNode.AppendChild(node);
							if (sceneData.DataType == "LocalImageSequence" && !mapDict.ContainsKey(sceneData.ResolvedKey))
							{
								mapDict.Add(sceneData.ResolvedKey, sceneData);
							}
						}
					}
				}
				XmlElement sseNode = result.CreateElement("SceneRef");
				seqNode.AppendChild(sseNode);
				sseNode.SetAttribute("sceneId", $"{product.Config.ID}");
				sseNode.SetAttribute("duration", $"{product.Duration}");
			}
			return result;
		}

		private long SeedProductList(PlaylistParameters playlistParameters, IList<Product> curProds, IList<Product> products)
		{
			long currentDuration = 0L;
			foreach (Product p in products)
			{
				if (CheckExclusiveRules(curProds, p))
				{
					p.Iteration = playlistParameters.Iteration;
					p.Duration = p.PlProps.Duration;
					currentDuration += p.Duration;
					curProds.Add(p);
					if (currentDuration >= playlistParameters.Duration)
					{
						break;
					}
				}
			}
			return currentDuration;
		}

		private long SeedProductListWithRepeatingProducts(PlaylistParameters playlistParameters, IList<Product> curProds, IList<Product> products)
		{
			long currentDuration = 0L;
			int noChangeCnt = 0;
			int iteration = playlistParameters.Iteration;
			while (true)
			{
				long lastDuration = currentDuration;
				foreach (Product p in products)
				{
					if (!CheckExclusiveRules(curProds, p))
					{
						continue;
					}
					if (p.PlProps.RepeatInterval == 0)
					{
						if (playlistParameters.ReloadAndRepeat)
						{
							Log.Error("The  product " + p.Name + " is included in a forever playlist with a repeat interval of 0.");
							continue;
						}
						if (iteration != p.PlProps.RepeatStart)
						{
							continue;
						}
					}
					else if (iteration < p.PlProps.RepeatStart || (iteration != p.PlProps.RepeatStart && (iteration - p.PlProps.RepeatStart) % p.PlProps.RepeatInterval != 0))
					{
						continue;
					}
					Product prod = new Product(p, iteration);
					prod.Duration = p.PlProps.Duration;
					currentDuration += prod.Duration;
					curProds.Add(prod);
					if (!playlistParameters.ReloadAndRepeat && currentDuration >= playlistParameters.Duration)
					{
						return currentDuration;
					}
				}
				if (playlistParameters.ReloadAndRepeat || currentDuration >= playlistParameters.Duration)
				{
					break;
				}
				if (lastDuration != currentDuration)
				{
					noChangeCnt = 0;
				}
				else if (++noChangeCnt >= 5)
				{
					break;
				}
				iteration++;
			}
			return currentDuration;
		}

		private long ResetProductDurations(IList<Product> curProds)
		{
			long currentDuration = 0L;
			foreach (Product p in curProds)
			{
				p.Duration = p.PlProps.Duration;
				currentDuration += p.Duration;
			}
			return currentDuration;
		}

		private long RemoveTimeFromPlaylist(long duration, long currentDuration, IList<Product> curProds, bool useProductStep)
		{
			long step = 1L;
			for (int i = curProds.Count - 1; i >= 0; i--)
			{
				Product p = curProds[i];
				if (useProductStep)
				{
					step = p.PlProps.Step;
				}
				if (p.Duration - step >= p.PlProps.Min && step > 0 && currentDuration - step >= duration)
				{
					long stepCnt = Math.Min((currentDuration - duration) / step, (p.Duration - p.PlProps.Min) / step);
					p.Duration -= step * stepCnt;
					currentDuration -= step * stepCnt;
				}
				if (currentDuration == duration)
				{
					break;
				}
			}
			return currentDuration;
		}

		private long AddTimeToPlaylist(long duration, long currentDuration, IList<Product> curProds, bool useProductStep)
		{
			long step = 1L;
			foreach (Product p in curProds)
			{
				if (useProductStep)
				{
					step = p.PlProps.Step;
				}
				if (p.Duration + step <= p.PlProps.Max && step > 0 && currentDuration + step <= duration)
				{
					long stepCnt = Math.Min((duration - currentDuration) / step, (p.PlProps.Max - p.Duration) / step);
					p.Duration += step * stepCnt;
					currentDuration += step * stepCnt;
				}
				if (currentDuration == duration)
				{
					break;
				}
			}
			return currentDuration;
		}

		private void LoadSceneRefs(Product p, DataAccessLayer dal)
		{
			XmlSerializer xs = new XmlSerializer(typeof(SceneDataDef));
			FileStream fs = null;
			SceneDataDef sd = null;
			string sceneDataPath = Path.Combine(Config.VizSceneRoot, p.ScenePath) + "_SceneRefs.xml";
			try
			{
				fs = new FileStream(sceneDataPath, FileMode.Open, FileAccess.Read, FileShare.Read);
				sd = (SceneDataDef)xs.Deserialize(fs);
				if (sd == null)
				{
					return;
				}
				foreach (DataRef r in sd.SceneDataRefs)
				{
					if (r.DataType == "LocalMapView")
					{
						float[] longLat = ImageCutter.ConvertCenterPoint(p.Config.FindKey(r.Key));
						CMRDef cmr = cmrs.Find(r.SubType, longLat[0], longLat[1]);
						if (cmr != null)
						{
							r.Key = r.Key + "-" + cmr.FileName;
						}
					}
					if (r.DataType == "LocalImageSequence" || r.DataType == "LocalImageSequenceStats")
					{
						float[] longLat2 = ImageCutter.ConvertCenterPoint(p.Config.FindKey(r.Key));
						ImageSequenceDef imageSeq = imageSeqs.Find(r.SubType, longLat2[0], longLat2[1]);
						if (imageSeq != null)
						{
							r.Key = r.Key + "-" + imageSeq.Type + "." + imageSeq.Area + "-" + r.MapWidth + "x" + r.MapHeight + "-" + r.MapWHRatio + "-" + imageSeq.GeoRefKey;
							r.ImageSeq = imageSeq;
						}
					}
				}
				LoadData(p.Config, sd.SceneDataRefs, dal);
				foreach (DataRef sdd in sd.SceneDataRefs)
				{
					if (sdd.DataType == "LocalMultipleClipAudio")
					{
						string directory = sdd.ResolvedKey;
						string fullDirectory = string.Empty;
						if (!Path.IsPathRooted(directory))
						{
							fullDirectory = Path.Combine(Config.VizDataRoot, directory);
						}
						string filename = string.Empty;
						DirectoryInfo di = new DirectoryInfo(fullDirectory);
						if (di.Exists)
						{
							FileInfo[] flist = di.GetFiles();
							int fileCount = flist.Length;
							if (fileCount > 0)
							{
								string keyName = p.Name + "-" + sdd.Name;
								int currentCounter = ReadCounter(keyName, dal);
								int fileIndex = currentCounter % fileCount;
								filename = directory + "/" + flist.GetValue(fileIndex).ToString();
								SaveCounter(keyName, ++currentCounter, dal);
							}
						}
						XmlNode n = sdd.Data.SelectSingleNode("LocalMultipleClipAudio/value");
						n.InnerText = filename;
						p.SceneDataRefs.Add(sdd);
					}
					else
					{
						p.SceneDataRefs.Add(sdd);
					}
				}
			}
			catch (Exception ex)
			{
				Log.Error("DynamicPlaylistEngine error loading scene data '{0}' for product('{1}') - '{2}':'{3}')", sceneDataPath, p.Name, ex.Message, ex.InnerException);
				throw;
			}
			finally
			{
				fs?.Close();
			}
		}

		private int ReadCounter(string key, DataAccessLayer dal)
		{
			int result = 0;
			XmlDocument d = dal.Get("Counter", key);
			if (d != null)
			{
				XmlNode nd = d.SelectSingleNode("Counter/Count");
				if (nd != null)
				{
					result = int.Parse(nd.InnerText);
				}
			}
			return result;
		}

		private void SaveCounter(string key, int value, DataAccessLayer dal)
		{
			XmlDocument rec = new XmlDocument();
			XmlElement rootNode = rec.CreateElement("Counter");
			rec.AppendChild(rootNode);
			XmlNode keyNode = rec.CreateNode("element", "Key", "");
			keyNode.InnerText = key;
			rootNode.AppendChild(keyNode);
			XmlNode cntNode = rec.CreateNode("element", "Count", "");
			cntNode.InnerText = value.ToString();
			rootNode.AppendChild(cntNode);
			dal.Store(rec);
		}

		private bool CheckExclusiveRules(IList<Product> curProds, Product p)
		{
			bool result = true;
			foreach (Product prod in curProds)
			{
				if (!p.isCompatible(prod.Name))
				{
					result = false;
					break;
				}
				if (!prod.isCompatible(p.Name))
				{
					result = false;
					break;
				}
			}
			return result;
		}

		private void BuildBucketEntries(IEnumerable<string> bucketList, Dictionary<string, DisplayBucketEntry> bucketDict)
		{
			List<string> xsds = new List<string>();
			xsds.Add(Path.Combine(Config.XmlSchemaRoot, "DisplayBuckets.xsd"));
			string bucketPath = Path.Combine(Config.ManagedConfigRoot, "DisplayBuckets.xml");
			XmlDocument dBucketDoc = null;
			if (File.Exists(bucketPath))
			{
				dBucketDoc = SETools.LoadXmlDocument(bucketPath, xsds);
			}
			int bucketOrder = 0;
			Log.Debug("GETTING BUCKET NAMES FOR BUCKETS:");
			foreach (string bucket in bucketList)
			{
				Log.Debug("BUCKET ID: {0}", bucket);
				DisplayBucketEntry entry = new DisplayBucketEntry
				{
					displayOrder = bucketOrder,
					displayName = ""
				};
				bucketOrder++;
				if (dBucketDoc != null)
				{
					XmlNode n = dBucketDoc.SelectSingleNode("Buckets/Bucket[@key='" + bucket + "']");
					if (n != null)
					{
						entry.displayName = n.Attributes.GetNamedItem("name").InnerText;
						Log.Debug("FOR BUCKET ID {0} FOUND BUCKET NAME {1}", bucket, entry.displayName);
					}
				}
				bucketDict[bucket] = entry;
			}
		}

		private void BuildIconEntries(IEnumerable<string> iconList, Dictionary<string, DisplayIconEntry> iconDict)
		{
			List<string> xsds = new List<string>();
			xsds.Add(Path.Combine(Config.XmlSchemaRoot, "DisplayIcons.xsd"));
			string iconPath = Path.Combine(Config.ManagedConfigRoot, "DisplayIcons.xml");
			XmlDocument dIconDoc = null;
			if (File.Exists(iconPath))
			{
				dIconDoc = SETools.LoadXmlDocument(iconPath, xsds);
			}
			Log.Debug("GETTING ICON NAMES FOR ICONS:");
			foreach (string icon in iconList)
			{
				Log.Debug("ICON ID: {0}", icon);
				DisplayIconEntry entry = new DisplayIconEntry
				{
					displayIcon = ""
				};
				if (dIconDoc != null)
				{
					XmlNode n = dIconDoc.SelectSingleNode("Icons/Icon[@key='" + icon + "']");
					if (n != null)
					{
						entry.displayIcon = n.Attributes.GetNamedItem("name").InnerText;
						Log.Debug("FOR ICON ID {0} FOUND ICON NAME {1}", icon, entry.displayIcon);
					}
				}
				iconDict[icon] = entry;
			}
		}

		private readonly string[] xsds;

		private FinalPlaylistOrderComparer displaySorter = new FinalPlaylistOrderComparer();

		private PriorityComparer prioritySorter = new PriorityComparer();

		private static Regex configRegex = new Regex("(?<!Cfg)\\.xml$");

		private XsltArgumentList xslArgs = new XsltArgumentList();

		private GeoImageTable<ImageSequenceDef> imageSeqs;

		private GeoImageTable<CMRDef> cmrs;

		public DynamicPlaylistEngine(GeoImageTable<ImageSequenceDef> imageSeqs, GeoImageTable<CMRDef> cmrs)
		{
			this.imageSeqs = imageSeqs;
			this.cmrs = cmrs;
			xsds = new string[2]
			{
				Path.Combine(Config.XmlSchemaRoot, "ProductDef.xsd"),
				Path.Combine(Config.XmlSchemaRoot, "Ruleset.xsd")
			};
		}
	}
}
