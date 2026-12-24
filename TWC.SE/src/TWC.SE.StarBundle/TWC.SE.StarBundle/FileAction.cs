using System;
using System.Collections.Generic;
using System.Text;
using System.Xml.Serialization;

namespace TWC.SE.StarBundle;

public abstract class FileAction
{
	public class ActionVersion : IComparable, IComparable<ActionVersion>, IEquatable<ActionVersion>
	{
		private ulong u_version;

		public ulong Version
		{
			get
			{
				return u_version;
			}
			set
			{
				u_version = value;
			}
		}

		public static bool isNull(ActionVersion obj)
		{
			return (object)obj == null;
		}

		public static bool operator !=(ActionVersion v1, ActionVersion v2)
		{
			return !(v1 == v2);
		}

		public static bool operator ==(ActionVersion v1, ActionVersion v2)
		{
			if (isNull(v1) && isNull(v2))
			{
				return true;
			}
			if (isNull(v1))
			{
				return false;
			}
			return v1.Equals(v2);
		}

		public static bool operator >(ActionVersion v1, ActionVersion v2)
		{
			if (isNull(v1) && isNull(v2))
			{
				return false;
			}
			if (isNull(v1))
			{
				return false;
			}
			return v1.CompareTo(v2) > 0;
		}

		public static bool operator <(ActionVersion v1, ActionVersion v2)
		{
			if (isNull(v1) && isNull(v2))
			{
				return false;
			}
			if (isNull(v1))
			{
				return true;
			}
			return v1.CompareTo(v2) < 0;
		}

		public static bool operator <=(ActionVersion v1, ActionVersion v2)
		{
			if (!(v1 == v2))
			{
				return v1 < v2;
			}
			return true;
		}

		public static bool operator >=(ActionVersion v1, ActionVersion v2)
		{
			if (!(v1 == v2))
			{
				return v1 > v2;
			}
			return true;
		}

		public ActionVersion(string version)
		{
			u_version = ulong.Parse(version);
		}

		public ActionVersion(ActionVersion version)
			: this(version.u_version)
		{
		}

		public ActionVersion(ulong version)
		{
			u_version = version;
		}

		public bool Equals(ActionVersion obj)
		{
			if (isNull(obj))
			{
				return false;
			}
			return Version == obj.Version;
		}

		public int CompareTo(ActionVersion other)
		{
			if (isNull(other))
			{
				return 1;
			}
			if (Version > other.Version)
			{
				return 1;
			}
			if (Version < other.Version)
			{
				return -1;
			}
			return 0;
		}

		public int CompareTo(object obj)
		{
			return CompareTo(obj as ActionVersion);
		}

		public override bool Equals(object obj)
		{
			return Equals(obj as ActionVersion);
		}

		public override int GetHashCode()
		{
			return ToString().GetHashCode();
		}

		public override string ToString()
		{
			return $"{u_version}";
		}

		public ActionVersion Clone()
		{
			return new ActionVersion(this);
		}
	}

	private string src;

	private string dest;

	private string starFlags;

	private string heId;

	private string type;

	private ActionVersion version;

	private bool sbModified;

	private List<string> starFlagsList;

	[XmlAttribute(AttributeName = "src")]
	public string Src
	{
		get
		{
			return src;
		}
		set
		{
			src = value;
		}
	}

	[XmlAttribute(AttributeName = "dest")]
	public string Dest
	{
		get
		{
			return dest.Replace('/', '\\');
		}
		set
		{
			dest = value;
		}
	}

	[XmlAttribute(AttributeName = "starFlags")]
	public string StarFlags
	{
		get
		{
			return starFlags;
		}
		set
		{
			starFlags = value;
			starFlagsList = null;
		}
	}

	[XmlAttribute(AttributeName = "heId")]
	public string HeId
	{
		get
		{
			return heId;
		}
		set
		{
			heId = value;
		}
	}

	[XmlAttribute(AttributeName = "version")]
	public string VersionString
	{
		get
		{
			if (!ActionVersion.isNull(version))
			{
				return version.ToString();
			}
			return null;
		}
		set
		{
			version = new ActionVersion(value);
		}
	}

	[XmlIgnore]
	public ActionVersion Version
	{
		get
		{
			return version;
		}
		set
		{
			version = value;
		}
	}

	[XmlIgnore]
	public string FileActionType
	{
		get
		{
			return type;
		}
		set
		{
			type = value;
		}
	}

	[XmlIgnore]
	public bool SBModified
	{
		get
		{
			return sbModified;
		}
		set
		{
			sbModified = value;
		}
	}

	[XmlIgnore]
	public IList<string> StarFlagsList
	{
		get
		{
			if (starFlagsList != null)
			{
				return starFlagsList;
			}
			if (!string.IsNullOrEmpty(starFlags))
			{
				starFlagsList = new List<string>(starFlags.Split(','));
			}
			else
			{
				starFlagsList = new List<string>();
			}
			return starFlagsList;
		}
	}

	private static bool SameString(string s1, string s2)
	{
		if (string.IsNullOrEmpty(s1) && string.IsNullOrEmpty(s2))
		{
			return true;
		}
		return s1 == s2;
	}

	protected FileAction()
	{
	}

	protected FileAction(FileAction action)
	{
		src = action.src;
		dest = action.dest;
		starFlags = action.starFlags;
		heId = action.heId;
		type = action.type;
		version = action.version.Clone();
	}

	public abstract FileAction Clone();

	public override string ToString()
	{
		StringBuilder stringBuilder = new StringBuilder();
		stringBuilder.Append("FileActionType: " + FileActionType + "\n");
		stringBuilder.Append("Source: " + Src + "\n");
		stringBuilder.Append("Destination: " + Dest + "\n");
		stringBuilder.Append("StarFlags: " + StarFlags + "\n");
		stringBuilder.Append(string.Concat("Version: ", Version, "\n"));
		return stringBuilder.ToString();
	}

	public bool IsSupersededBy(FileAction action)
	{
		if (Version > action.Version)
		{
			return false;
		}
		if (!SameString(Dest, action.Dest))
		{
			return false;
		}
		if (!SameString(HeId, action.HeId))
		{
			return false;
		}
		if (SameString(StarFlags, action.StarFlags))
		{
			return true;
		}
		IList<string> list = StarFlagsList;
		IList<string> list2 = action.StarFlagsList;
		foreach (string item in list2)
		{
			if (!list.Contains(item))
			{
				return false;
			}
		}
		return true;
	}
}
