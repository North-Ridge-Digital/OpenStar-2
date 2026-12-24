using System.Collections.Generic;

namespace TWC.I2.Util
{
	public interface IMachineConfigManager
	{
		string GetHeadendId();

		IList<string> GetFlags();

		bool HasFlag(string flag);
	}
}
