using System.Collections.Generic;
using System;

namespace TWC.I2.RenderController.Viz
{
	internal class VizCommandLog
	{

		private List<Playlist> playlists = new List<Playlist>();

		private static readonly VizCommandLog instance = new VizCommandLog();

		public static VizCommandLog Instance => instance;

		public void AddPlaylist(string playlistId)
		{
			lock (playlists)
			{
				int index = IndexOf(playlistId);
				if (index >= 0)
				{
					throw new ApplicationException($"Playlist '{playlistId}' already exists");
				}
				playlists.Add(new Playlist(playlistId));
			}
		}

		public void RemovePlaylist(string playlistId)
		{
			lock (playlists)
			{
				int index = IndexOf(playlistId);
				if (index >= 0)
				{
					playlists.RemoveAt(index);
				}
			}
		}

		public void Include(string playlistId, VizTimedCommand cmd)
		{
			lock (playlists)
			{
				Playlist playlist = FindPlaylist(playlistId);
				if (playlist == null)
				{
					throw new ApplicationException($"Playlist '{playlistId}' not found");
				}
				playlist.Add(cmd);
			}
		}
		private class Playlist : List<VizTimedCommand>
		{

			public Playlist(string id)
			{
				this.id = id;
			}
			private readonly string id;

			public string Id => id;
		}

		public IEnumerable<VizTimedCommand> PlaylistCommands(string playlistId)
		{
			lock (playlists)
			{
				Playlist playlist = FindPlaylist(playlistId);
				if (playlist == null)
				{
					yield break;
				}
				foreach (VizTimedCommand item in playlist)
				{
					yield return item;
				}
			}
		}

		public IEnumerable<VizTimedCommand> AllPlaylistCommands()
		{
			lock (playlists)
			{
				foreach (Playlist p in playlists)
				{
					foreach (VizTimedCommand item in p)
					{
						yield return item;
					}
				}
			}
		}

		private int IndexOf(string playlistId)
		{
			return playlists.FindIndex((Playlist p) => p.Id == playlistId);
		}

		private Playlist FindPlaylist(string playlistId)
		{
			int index = IndexOf(playlistId);
			if (index < 0)
			{
				return null;
			}
			return playlists[index];
		}
	}
}
