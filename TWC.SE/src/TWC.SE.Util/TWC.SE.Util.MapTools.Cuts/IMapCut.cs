namespace TWC.SE.Util.MapTools.Cuts;

public interface IMapCut
{
	MapPoint LowerLeft { get; }

	MapPoint UpperRight { get; }

	MapPoint CenterPoint { get; }

	double HorizontalDistance { get; }

	double AspectRatio { get; }
}
