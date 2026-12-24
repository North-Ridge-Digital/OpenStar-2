using System.Collections.Generic;
using System.IO;
using System.Linq;
using System;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Updater
{
	public class InstallManager
	{
		public const int MaximumRetriesWithoutDirectoryChange = 10;

		private static DisposableList<Install> FindNeededUpdates(bool ignoreNeeds)
		{
			if (!Directory.Exists(Configure.UpgradesFolder))
			{
				return null;
			}
			DisposableList<Install> updates = new DisposableList<Install>();
			try
			{
				string[] installs = Directory.GetFiles(Configure.UpgradesFolder, "*.zip");
				foreach (Install install in installs.Select((string file) => new Install(file)))
				{
					try
					{
						if (!ignoreNeeds && !install.IsNeeded())
						{
							install.Delete();
							install.Dispose();
							continue;
						}
					}
					catch (Exception)
					{
						install.Dispose();
						throw;
					}
					updates.Add(install);
				}
				return updates;
			}
			catch (Exception)
			{
				updates.Dispose();
				throw;
			}
		}

		public static DisposableList<Install> FindUpdates(bool usingForce)
		{
			DisposableList<Install> updates = FindNeededUpdates(usingForce);
			try
			{
				if (updates == null || updates.Count == 0)
				{
					return updates;
				}
				if (!usingForce)
				{
					List<Install> notReady = updates.Where((Install update) => !update.IsNeeded() || !update.IsReady()).ToList();
					foreach (Install remove in notReady)
					{
						updates.Remove(remove);
					}
				}
			}
			catch (Exception)
			{
				updates?.Dispose();
				throw;
			}
			return updates;
		}

		public static DisposableList<Install> FindUpdates(bool usingForce, string targetRelease)
		{
			if (!Directory.Exists(Configure.UpgradesFolder))
			{
				return null;
			}
			string installPath = Path.Combine(Configure.UpgradesFolder, targetRelease + ".zip");
			if (File.Exists(installPath))
			{
				Install install = new Install(installPath);
				if (usingForce)
				{
					return new DisposableList<Install>(new Install[1] { install });
				}
				try
				{
					if (install.IsNeeded())
					{
						if (install.IsReady())
						{
							return new DisposableList<Install>(new Install[1] { install });
						}
						DisposableList<Install> updates = FindNeededUpdates(ignoreNeeds: false);
						try
						{
							List<Install> needed = install.FindNeeded(updates);
							if (needed == null || needed.Count == 0)
							{
								updates.Dispose();
								install.Dispose();
								return null;
							}
							foreach (Install update in updates.Where((Install item) => !needed.Contains(item)))
							{
								update.Dispose();
							}
							if (!usingForce)
							{
								List<Install> notReady = needed.Where((Install install2) => !install2.IsReady()).ToList();
								foreach (Install remove in notReady)
								{
									needed.Remove(remove);
								}
							}
							return new DisposableList<Install>(needed.ToArray());
						}
						catch (Exception)
						{
							updates.Dispose();
							throw;
						}
					}
					install.Dispose();
					return null;
				}
				catch (Exception)
				{
					install.Dispose();
					throw;
				}
			}
			return null;
		}

		public static InstallResult InstallUpdate(Install update, bool inProgress)
		{
			try
			{
				using (update)
				{
					return update.Apply(inProgress);
				}
			}
			catch (Exception ex)
			{
				Log.Error("Error applying install '{0}': {1}", update.Name, ex.ToString());
			}
			return InstallResult.Failure;
		}
	}
}
