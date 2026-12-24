using System;
using System.Collections.Generic;
using System.Data;
using System.Reflection;
using System.Xml;

namespace TWC.Util;

public static class PropertyLoader
{
	public delegate object GetValueAction(string name);

	public delegate IEnumerable<KeyValuePair<string, object>> ValueIterator();

	[AttributeUsage(AttributeTargets.Property, AllowMultiple = false, Inherited = true)]
	public class PropertyMapAttribute : Attribute
	{
		private bool required;

		private string dataSourceName;

		public bool Required
		{
			get
			{
				return required;
			}
			set
			{
				required = value;
			}
		}

		public string DataSourceName
		{
			get
			{
				return dataSourceName;
			}
			set
			{
				dataSourceName = value;
			}
		}

		internal static PropertyMapAttribute GetPropertyMapAttribute(PropertyInfo pi)
		{
			PropertyMapAttribute result = null;
			object[] customAttributes = pi.GetCustomAttributes(typeof(PropertyMapAttribute), inherit: true);
			int num = 0;
			if (num < customAttributes.Length)
			{
				object obj = customAttributes[num];
				result = obj as PropertyMapAttribute;
			}
			return result;
		}
	}

	public static T LoadObject<T>(T objectToLoad, ValueIterator dataSource)
	{
		foreach (KeyValuePair<string, object> item in dataSource())
		{
			SetValue(objectToLoad, item.Key, item.Value);
		}
		return objectToLoad;
	}

	public static T LoadObject<T>(T objectToLoad, bool checkingRequired, GetValueAction value)
	{
		PropertyInfo[] properties = objectToLoad.GetType().GetProperties();
		foreach (PropertyInfo propertyInfo in properties)
		{
			PropertyMapAttribute propertyMapAttribute = PropertyMapAttribute.GetPropertyMapAttribute(propertyInfo);
			bool flag = false;
			string text = propertyInfo.Name;
			if (propertyMapAttribute != null)
			{
				flag = propertyMapAttribute.Required;
				text = propertyMapAttribute.DataSourceName ?? propertyInfo.Name;
			}
			try
			{
				SetValue(objectToLoad, propertyInfo, value(text));
			}
			catch
			{
				if (flag && checkingRequired)
				{
					throw new KeyNotFoundException($"The field: \"{text}\" required to load type: \"{objectToLoad.GetType().Name}\" was not found in the data source.");
				}
			}
		}
		return objectToLoad;
	}

	public static T LoadObject<T>(T objectToLoad, GetValueAction valueGetter)
	{
		return LoadObject(objectToLoad, checkingRequired: true, valueGetter);
	}

	public static T LoadObject<T>(T objectToLoad, IDataRecord data, bool checkingRequired)
	{
		return LoadObject(objectToLoad, checkingRequired, (string name) => data[name]);
	}

	public static T LoadObject<T>(T objectToLoad, IDataRecord data)
	{
		return LoadObject(objectToLoad, data, checkingRequired: true);
	}

	public static T LoadObject<T>(T objectToLoad, XmlNode data, bool checkingRequired)
	{
		return LoadObject(objectToLoad, checkingRequired, (string name) => data[name]);
	}

	public static void SetValue(object objectToLoad, string propertyName, object value)
	{
		if (objectToLoad != null && !string.IsNullOrEmpty(propertyName))
		{
			PropertyInfo property = objectToLoad.GetType().GetProperty(propertyName);
			SetValue(objectToLoad, property, value);
		}
	}

	public static void SetValue(object objectToLoad, PropertyInfo pi, object value)
	{
		if (pi.PropertyType.IsEnum)
		{
			pi.SetValue(objectToLoad, Enum.Parse(pi.PropertyType, value.ToString()), null);
			return;
		}
		MethodInfo method = pi.PropertyType.GetMethod("Parse", BindingFlags.Static | BindingFlags.Public, null, new Type[1] { typeof(string) }, null);
		if (method != null)
		{
			pi.SetValue(objectToLoad, method.Invoke(objectToLoad, new object[1] { value.ToString() }), null);
		}
		else
		{
			pi.SetValue(objectToLoad, value.ToString(), null);
		}
	}
}
