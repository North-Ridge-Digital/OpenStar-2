using System.Collections.Generic;
using System.Collections;
using System.IO;
using System.Linq;
using System.Management.Automation;
using System.Xml.Serialization;
using System;
using TWC.SE.Util.Zip;
using TWC.SE.Util;
using TWC.Util.Logging;

namespace TWC.I2.Updater
{
	public class VersionedProduct
	{

		public VersionedProduct()
		{
		}

		public VersionedProduct(string name, Version version)
		{
			this.name = name;
			this.version = version;
		}
		private string name;

		private Version version;

		[XmlText]
		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		[XmlAttribute("version")]
		public string VersionString
		{
			get
			{
				if (!(version != null))
				{
					return null;
				}
				return version.ToString();
			}
			set
			{
				version = Install.ParseVersion(value);
			}
		}

		[XmlIgnore]
		public Version Version
		{
			get
			{
				return version;
			}
			set
			{
				version = value;
			}
		}
	}

	public class InstalledProduct
	{

		[XmlIgnore]
		public Version Version { get; set; }

		[XmlElement("Valid")]
		public bool Valid { get; set; }

		[XmlElement("InstallDate")]
		public DateTime InstallDate { get; set; }

		[XmlArray("History")]
		public List<InstalledProduct> History { get; set; }

		public InstalledProduct()
		{
			Valid = false;
		}

		public InstalledProduct(string name, Version version, bool valid, DateTime installDate)
		{
			Name = name;
			Version = version;
			Valid = valid;
			InstallDate = installDate;
		}
		[XmlElement("Name")]
		public string Name { get; set; }

		[XmlElement("Version")]
		public string VersionString
		{
			get
			{
				if (!(Version != null))
				{
					return null;
				}
				return Version.ToString();
			}
			set
			{
				Version = Install.ParseVersion(value);
			}
		}
	}

	[XmlType("ProductInstall")]
	public class InstallManifest
	{
		private bool stopClient = true;

		private string name;

		private Version version;

		private string[] updates;

		private DateTime applyDate = DateTime.MinValue;

		private VersionedProduct[] requires;

		[XmlElement("Name")]
		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		[XmlElement("Version")]
		public string VersionString
		{
			get
			{
				if (!(version != null))
				{
					return null;
				}
				return version.ToString();
			}
			set
			{
				version = Install.ParseVersion(value);
			}
		}

		[XmlIgnore]
		public Version Version
		{
			get
			{
				return version;
			}
			set
			{
				version = value;
			}
		}

		[XmlArray("Updates")]
		[XmlArrayItem("Version", typeof(string))]
		public string[] Updates
		{
			get
			{
				return updates;
			}
			set
			{
				updates = value;
			}
		}

		[XmlArray("Requires")]
		[XmlArrayItem("Product", typeof(VersionedProduct))]
		public VersionedProduct[] Requires
		{
			get
			{
				return requires;
			}
			set
			{
				requires = value;
			}
		}

		[XmlElement("ApplyDate")]
		public string ApplyDate
		{
			get
			{
				return applyDate.ToString();
			}
			set
			{
				applyDate = DateTime.Parse(value);
			}
		}

		[XmlElement("StopClient")]
		public bool StopClient
		{
			get
			{
				return stopClient;
			}
			set
			{
				stopClient = value;
			}
		}

		[XmlElement("ContinueOnError")]
		public bool ContinueOnError { get; set; }

		[XmlIgnore]
		public bool IsTimeToProcess => applyDate < DateTime.Now;
	}

	public class InstallCatalog
	{
		public static InstalledProduct FindProduct(string name)
		{
			string productPath = Path.Combine(Configure.SystemRoot, Path.Combine("Upgrades\\Catalogs", name.ToLower() + ".xml"));
			if (File.Exists(productPath))
			{
				return SETools.DeserializeObject<InstalledProduct>(productPath);
			}
			return null;
		}

		public static void UpdateProduct(string name, Version version, bool valid, DateTime installDate)
		{
			InstalledProduct product = new InstalledProduct(name, version, valid, installDate);
			string productDir = Path.Combine(Configure.SystemRoot, "Upgrades\\Catalogs");
			string productPath = Path.Combine(productDir, name.ToLower() + ".xml");
			if (!Directory.Exists(productDir))
			{
				Directory.CreateDirectory(productDir);
			}
			if (File.Exists(productPath))
			{
				InstalledProduct currProduct = SETools.DeserializeObject<InstalledProduct>(productPath);
				product.History = currProduct.History;
				product.History = new InstalledProduct[1] { currProduct }.Concat(product.History).ToList();
			}
			if (product.History != null)
			{
				product.History.ForEach(delegate(InstalledProduct h)
				{
					h.History = null;
				});
			}
			SETools.SerializeObject(product, productPath);
		}
	}

	public class Install : IDisposable
	{

		public static Version ParseVersion(string value)
		{
			if (string.IsNullOrEmpty(value))
			{
				return null;
			}
			string[] values = value.Split('.');
			return values.Length switch
			{
				0 => new Version(int.Parse(value), 0, 0, 0), 
				1 => new Version(int.Parse(values[0]), 0, 0, 0), 
				2 => new Version(int.Parse(values[0]), int.Parse(values[1]), 0, 0), 
				3 => new Version(int.Parse(values[0]), int.Parse(values[1]), int.Parse(values[2]), 0), 
				4 => new Version(int.Parse(values[0]), int.Parse(values[1]), int.Parse(values[2]), int.Parse(values[3])), 
				_ => throw new ApplicationException("Version string not in correct format"), 
			};
		}
		private const string MANIFEST_FILE = "manifest.xml";

		private ZipUtility zip;

		private InstallManifest manifest;

		public string Name => Path.GetFileName(zip.ZipFile.Name);

		public Install(string FileName)
		{
			zip = new ZipUtility(FileName);
		}

		public InstallManifest Manifest
		{
			get
			{
				if (manifest == null)
				{
					string manifestFile = ExtractManifest(overwrite: true);
					Log.Info("Reading Update '{0}' manifest '{1}'", Name, manifestFile);
					manifest = SETools.DeserializeObject<InstallManifest>(manifestFile);
				}
				return manifest;
			}
		}

		public void Dispose()
		{
			zip.ZipFile.Close();
		}

		public bool IsNeeded()
		{
			Log.Info("Checking if update '{0}' is needed", Name);
			manifest = Manifest;
			InstalledProduct product = InstallCatalog.FindProduct(manifest.Name);
			if (product != null && product.Version == manifest.Version)
			{
				Log.Info("Update '{0}' has already been installed", Name);
				return false;
			}
			if (manifest.Updates == null || manifest.Updates.Length == 0)
			{
				product = InstallCatalog.FindProduct(manifest.Name);
				if (product != null && manifest.Version < product.Version)
				{
					Log.Info("Update '{0}' (or a higher version) has already been installed", Name);
					return false;
				}
			}
			return true;
		}

		public bool IsReady()
		{
			Log.Info("Checking if update '{0}' is ready", Name);
			manifest = Manifest;
			if (!manifest.IsTimeToProcess)
			{
				Log.Info("Update does not need to be installed because ApplyDate has not passed");
				return false;
			}
			if (manifest.Updates != null && manifest.Updates.Length > 0)
			{
				InstalledProduct product = InstallCatalog.FindProduct(manifest.Name);
				bool hasPrev = false;
				if (product != null)
				{
					string[] updates = manifest.Updates;
					foreach (string update in updates)
					{
						if (product.Valid && product.Version == ParseVersion(update))
						{
							hasPrev = true;
							break;
						}
					}
				}
				if (!hasPrev)
				{
					Log.Info("Update does not need to be installed because it doesn't apply to the products installed");
					return false;
				}
			}
			if (manifest.Requires != null)
			{
				VersionedProduct[] requires = manifest.Requires;
				foreach (VersionedProduct requirement in requires)
				{
					InstalledProduct product2 = InstallCatalog.FindProduct(requirement.Name);
					if (product2 == null || !product2.Valid || product2.Version < requirement.Version)
					{
						Log.Info("Update can not be installed because it is missing dependency '{0} v{1}'", requirement.Name, requirement.VersionString);
						return false;
					}
				}
			}
			Log.Debug("Update '{0}' is ready", Name);
			return true;
		}

		public List<Install> FindNeeded(IEnumerable<Install> updates)
		{
			if (FindNeeded(updates, new List<Install>(), out var needed))
			{
				return needed;
			}
			return null;
		}

		private bool FindNeeded(IEnumerable<Install> updates, List<Install> current, out List<Install> needed)
		{
			needed = new List<Install>();
			if (current.Contains(this))
			{
				return true;
			}
			Log.Info("Finding dependent updates for '{0}'", Name);
			manifest = Manifest;
			if (manifest.Updates == null || manifest.Updates.Length == 0)
			{
				foreach (Install need in current)
				{
					if (manifest.Name.ToLower() == need.Name.ToLower() && manifest.Version < need.Manifest.Version)
					{
						return true;
					}
				}
			}
			if (manifest.Updates != null && manifest.Updates.Length > 0)
			{
				bool hasPrev = false;
				InstalledProduct product = InstallCatalog.FindProduct(manifest.Name);
				if (product != null)
				{
					string[] updates2 = manifest.Updates;
					foreach (string update in updates2)
					{
						if (product.Valid && product.Version == ParseVersion(update))
						{
							hasPrev = true;
							break;
						}
					}
				}
				string[] updates3 = manifest.Updates;
				foreach (string update2 in updates3)
				{
					if (hasPrev)
					{
						break;
					}
					Version version = ParseVersion(update2);
					foreach (Install install in updates)
					{
						if (manifest.Name.ToLower() == install.Manifest.Name.ToLower() && version == install.Manifest.Version && install.FindNeeded(updates, current, out var toAdd))
						{
							needed.AddRange(toAdd);
							hasPrev = true;
							break;
						}
					}
				}
				if (!hasPrev)
				{
					Log.Info("Update '{0}' can not be installed because it doesn't have a version to upgrade from", Name);
					return false;
				}
			}
			if (manifest.Requires != null)
			{
				VersionedProduct[] requires = manifest.Requires;
				foreach (VersionedProduct requirement in requires)
				{
					bool hasReq = false;
					InstalledProduct product2 = InstallCatalog.FindProduct(requirement.Name);
					if (product2 != null && product2.Valid && product2.Version >= requirement.Version)
					{
						hasReq = true;
					}
					foreach (Install install2 in updates)
					{
						if (!hasReq)
						{
							List<Install> total = new List<Install>();
							total.AddRange(current);
							total.AddRange(needed);
							if (requirement.Name.ToLower() == install2.Manifest.Name.ToLower() && install2.Manifest.Version >= requirement.Version && install2.FindNeeded(updates, total, out var toAdd2))
							{
								needed.AddRange(toAdd2);
								hasReq = true;
							}
							continue;
						}
						break;
					}
					if (!hasReq)
					{
						Log.Info("Update '{0}' can not be installed because it is missing dependency '{1} v{2}'", Name, requirement.Name, requirement.VersionString);
						return false;
					}
				}
			}
			needed.Add(this);
			return true;
		}

		public InstallResult Apply(bool inProgress)
		{
			string manifestFile = ExtractManifest(overwrite: false);
			return Apply(manifestFile, inProgress);
		}

		public void Delete()
		{
			try
			{
				string manifestFile = GetManifestName();
				if (File.Exists(manifestFile))
				{
					File.Delete(manifestFile);
				}
				zip.ZipFile.Close();
				if (File.Exists(zip.ZipFile.Name))
				{
					File.Delete(zip.ZipFile.Name);
				}
			}
			catch (Exception)
			{
			}
		}

		private InstallResult Apply(string manifestFile, bool inProgress)
		{
			Log.Info("Applying update " + manifestFile);
			string tempPath = Path.Combine(Configure.VolatileRoot, Name);
			InstallManifest manifest = SETools.DeserializeObject<InstallManifest>(manifestFile);
			InstallResult result = InstallResult.Failure;
			try
			{
				result = PerformInstall(tempPath, inProgress);
				UpdateCatalogInfo(manifest, result);
				if (result != InstallResult.Failure && result != InstallResult.InProgressRebootNeeded)
				{
					Delete();
				}
			}
			finally
			{
				zip.ZipFile.Close();
				try
				{
					Directory.Delete(tempPath, recursive: true);
				}
				catch (Exception)
				{
				}
			}
			return result;
		}

		private InstallResult PerformInstall(string tempPath, bool inProgress)
		{
			zip.ExtractAll(tempPath);
			string scriptFile = Path.Combine(tempPath, "run.ps1");
			if (!File.Exists(scriptFile))
			{
				return InstallResult.Failure;
			}
			Log.Info("Running script: {0}", scriptFile);
			using StreamReader myFile = new StreamReader(scriptFile);
			string scriptText = "$continueFlag = '" + inProgress + "';  set-location \"" + tempPath + "\\\"\n" + myFile.ReadToEnd();
			using RunspaceInvoke invoker = new RunspaceInvoke();
			IList errors = null;
			foreach (PSObject result in invoker.Invoke(scriptText, null, out errors))
			{
				if (result != null)
				{
					Log.Debug(result.ToString());
				}
			}
			bool hadErrors = false;
			if (errors.Count > 0)
			{
				Log.Error("Script executed with errors.");
				foreach (PSObject error in errors)
				{
					if (error != null)
					{
						ErrorRecord record = error.BaseObject as ErrorRecord;
						string msg = $"Error message: {record.Exception.Message}\nFullyQualified ErrorId: {record.FullyQualifiedErrorId}\nLine: {record.InvocationInfo.Line}\nLine message: {record.InvocationInfo.PositionMessage}";
						Log.Error(msg);
					}
				}
				hadErrors = true;
			}
			InstallResult installResult = InstallResult.Failure;
			using (IEnumerator<PSObject> enumerator3 = invoker.Invoke("$install_result", null, out errors).GetEnumerator())
			{
				if (enumerator3.MoveNext())
				{
					PSObject result2 = enumerator3.Current;
					if (result2 == null)
					{
						Log.Error("$install_result is not defined");
						return installResult;
					}
					if (result2.BaseObject.GetType() == typeof(int))
					{
						int value = (int)result2.BaseObject;
						if (value < 0 || value > 4)
						{
							Log.Error("$install_result out of range: {0}", value);
							return installResult;
						}
						if (!hadErrors || value == 4)
						{
							installResult = (InstallResult)value;
						}
					}
					else
					{
						Log.Error("$install_result is not of type int");
					}
				}
			}
			return installResult;
		}

		private void UpdateCatalogInfo(InstallManifest install, InstallResult result)
		{
			switch (result)
			{
			case InstallResult.InProgressRebootNeeded:
				break;
			default:
				InstallCatalog.UpdateProduct(install.Name, install.Version, valid: true, DateTime.Now);
				break;
			case InstallResult.Failure:
				if (!install.ContinueOnError)
				{
					InstalledProduct product = InstallCatalog.FindProduct(install.Name);
					if (product != null)
					{
						InstallCatalog.UpdateProduct(product.Name, install.Version, valid: false, product.InstallDate);
					}
				}
				break;
			}
		}

		private string GetManifestName()
		{
			return $"{zip.ZipFile.Name}.manifest";
		}

		private string ExtractManifest(bool overwrite)
		{
			string manifestFile = GetManifestName();
			if (!overwrite && File.Exists(manifestFile))
			{
				return manifestFile;
			}
			zip.Extract("manifest.xml", manifestFile);
			return manifestFile;
		}
	}
}
