using System;
using System.Collections.Generic;
using System.Linq;
using System.Reflection;

namespace TWC.Util;

public static class DisposableHelper
{
	public delegate bool ValidateType(MemberInfo m);

	private delegate IDisposable GetValue(MemberInfo m, object o);

	private delegate void ClearValue(MemberInfo m, object o);

	public static bool NullValidateType(MemberInfo m)
	{
		return true;
	}

	public static bool ValidateDisposableType(MemberInfo m)
	{
		if (m.MemberType != MemberTypes.Field || !typeof(IDisposable).IsAssignableFrom((m as FieldInfo).FieldType))
		{
			if (m.MemberType == MemberTypes.Property)
			{
				return typeof(IDisposable).IsAssignableFrom((m as PropertyInfo).PropertyType);
			}
			return false;
		}
		return true;
	}

	public static HashSet<MemberInfo> BuildListOfManagedDisposableItems(Type t)
	{
		HashSet<MemberInfo> set = new HashSet<MemberInfo>();
		return BuildListOfManagedDisposableItems(set, t, ValidateDisposableType);
	}

	public static HashSet<MemberInfo> BuildListOfManagedDisposableItems(HashSet<MemberInfo> set, Type t, ValidateType validateType)
	{
		IEnumerable<MemberInfo> enumerable = from m in t.GetMembers(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.GetField | BindingFlags.GetProperty)
			where m.GetCustomAttributes(typeof(DisposableItemAttribute), inherit: true).Length > 0 && validateType(m)
			select m;
		foreach (MemberInfo item in enumerable)
		{
			set.Add(item);
		}
		if (!(t.BaseType == null))
		{
			return BuildListOfManagedDisposableItems(set, t.BaseType, validateType);
		}
		return set;
	}

	public static void DisposeOfManagedDisposableItems(object disposableObject)
	{
		HashSet<MemberInfo> source = BuildListOfManagedDisposableItems(disposableObject.GetType());
		DisposeOfManagedDisposableItems(disposableObject, from m in source
			where m is FieldInfo
			select m as FieldInfo, (MemberInfo m, object o) => (m as FieldInfo).GetValue(o) as IDisposable, delegate(MemberInfo m, object o)
		{
			(m as FieldInfo).SetValue(o, null);
		});
		DisposeOfManagedDisposableItems(disposableObject, from m in source
			where m is PropertyInfo
			select m as PropertyInfo, (MemberInfo m, object o) => (m as PropertyInfo).GetValue(o, null) as IDisposable, delegate(MemberInfo m, object o)
		{
			(m as PropertyInfo).SetValue(o, null, null);
		});
	}

	private static void DisposeOfManagedDisposableItems(object disposableObject, IEnumerable<MemberInfo> mis, GetValue getValue, ClearValue clearValue)
	{
		foreach (MemberInfo mi in mis)
		{
			IDisposable disposable = getValue(mi, disposableObject);
			if (disposable != null)
			{
				disposable.Dispose();
				clearValue(mi, disposableObject);
			}
		}
	}
}
