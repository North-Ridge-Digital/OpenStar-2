namespace ISceneExport;

public interface ITexture
{
	TextureOptimization Optimization { set; }

	TextureCompression Compression { get; set; }

	IImage Image { get; }

	int ImageWidth { get; }

	int ImageHeight { get; }
}
