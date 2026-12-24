using System.Collections.Generic;
using System.Configuration;
using System.Diagnostics;

namespace ShellDotNet
{
	public class ProcessComparer : IEqualityComparer<Process>
	{
		public bool Equals(Process x, Process y)
		{
			return x.Id == y.Id;
		}

		public int GetHashCode(Process obj)
		{
			return base.GetHashCode();
		}
	}

	public class ShellProcess : Process
	{
		public override bool Equals(object obj)
		{
			return base.Id == ((Process)obj).Id;
		}

		public override int GetHashCode()
		{
			return base.GetHashCode();
		}
	}

	public class MenuStripConfigSection : ConfigurationSection
	{
		[ConfigurationProperty("MenuItems")]
		public MenuItemCollection MenuRootItems => (MenuItemCollection)base["MenuItems"];
	}

	[ConfigurationCollection(typeof(MenuItem))]
	public class MenuItemCollection : ConfigurationElementCollection
	{

		protected override ConfigurationElement CreateNewElement()
		{
			return new MenuItem();
		}

		protected override object GetElementKey(ConfigurationElement element)
		{
			return ((MenuItem)element).Text;
		}
		public MenuItem this[int idx] => (MenuItem)BaseGet(idx);
	}

	public class MenuItem : ConfigurationElement
	{
		[ConfigurationProperty("text", IsRequired = true, IsKey = true)]
		public string Text
		{
			get
			{
				return (string)base["text"];
			}
			set
			{
				base["text"] = value;
			}
		}

		[ConfigurationProperty("confirm", IsRequired = false, IsKey = false)]
		public bool Confirm
		{
			get
			{
				return (bool)base["confirm"];
			}
			set
			{
				base["confirm"] = value;
			}
		}

		[ConfigurationProperty("prog", IsRequired = true, IsKey = false)]
		public string Prog
		{
			get
			{
				return (string)base["prog"];
			}
			set
			{
				base["prog"] = value;
			}
		}

		[ConfigurationProperty("icon", IsRequired = false, IsKey = false)]
		public string Icon
		{
			get
			{
				return (string)base["icon"];
			}
			set
			{
				base["icon"] = value;
			}
		}

		[ConfigurationProperty("args", IsRequired = false, IsKey = false)]
		public string Args
		{
			get
			{
				return (string)base["args"];
			}
			set
			{
				base["args"] = value;
			}
		}

		[ConfigurationProperty("category", IsRequired = false, IsKey = false)]
		public string Category
		{
			get
			{
				return (string)base["category"];
			}
			set
			{
				base["category"] = value;
			}
		}

		[ConfigurationProperty("users", IsRequired = false, IsKey = false)]
		public string Users
		{
			get
			{
				return (string)base["users"];
			}
			set
			{
				base["users"] = value;
			}
		}
	}
}
