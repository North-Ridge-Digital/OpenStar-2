using System.Collections.Generic;
using TWC.I2.Util.DataAccess;

namespace TWC.I2.PlaylistManagement
{
	public interface IDynamicPlaylistEngine
	{
		PlaylistInfo BuildPlaylist(PlaylistParameters playlistParameters, IEnumerable<string> prodDirs, bool canRepeatProducts, DataAccessLayer data);

		PlaylistInfo BuildPlaylist(PlaylistParameters playlistParameters, IEnumerable<string> prodDirs, IEnumerable<string> bucketList, IEnumerable<string> iconList, bool canRepeatProducts, DataAccessLayer data, Dictionary<string, DataRef> mapDict);
	}
}
