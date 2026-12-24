using System;

namespace TWC.Util;

[AttributeUsage(AttributeTargets.Property | AttributeTargets.Field, AllowMultiple = false, Inherited = true)]
public class DisposableItemAttribute : Attribute
{
}
