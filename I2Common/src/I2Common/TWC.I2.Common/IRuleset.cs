using System.Collections.Generic;
using System.Xml;
using System;

namespace TWC.I2.Common
{
	public interface IRuleset<T> : IDisposable
	{
		void AddDefaultModuleGlobal(string name, object value);

		T Evaluate(IDictionary<string, XmlDocument> data);
	}
}
