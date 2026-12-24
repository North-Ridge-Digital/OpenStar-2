using System.Collections.Generic;

namespace Viz.Remoting;

public abstract class Scene : Base
{
	public enum AlphaClearValues
	{
		Virtual,
		Fullscreen,
		Overlay
	}

	public enum VideoFormat
	{
		Rgb,
		Rgba
	}

	public enum VideoDownload
	{
		Progressive,
		Interlaced
	}

	public abstract string Name { get; }

	public abstract Container Root { get; }

	public abstract Stage Stage { get; }

	public abstract Material BackgroundColor { get; set; }

	public abstract Texture BackgroundImage { get; set; }

	public abstract bool BackgroundImageActive { get; set; }

	public abstract AlphaClearValues AlphaClearValue { get; set; }

	public abstract float Alpha { set; }

	public abstract int CurrentCamera { get; set; }

	public abstract IEnumerable<Function> Functions { get; }

	public abstract VideoFormat GetVideoFormat(int video);

	public abstract void SetVideoFormat(int video, VideoFormat format);

	public abstract VideoDownload GetVideoDownload(int video);

	public abstract void SetVideoDownload(int video, VideoDownload download);

	public abstract Function GetFunction(string name);

	public abstract Function CreateFunction(string name);

	public abstract bool DeleteFunction(string name);

	public abstract bool DeleteFunction(Function func);
}
