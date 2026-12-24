
namespace TWC.I2.PlaylistManagement
{
	public interface IGeoImageDef
	{
		string Type { get; set; }

		string Area { get; set; }

		float LowerLeftLong { get; set; }

		float LowerLeftLat { get; set; }

		float UpperRightLong { get; set; }

		float UpperRightLat { get; set; }
	}
}
