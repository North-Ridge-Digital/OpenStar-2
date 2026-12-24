using System.ComponentModel;

namespace TWC.Util.Configuration;

[Description("An e-mail address.")]
public class EmailAddress
{
	private string address;

	[Description("The destination address of an e-mail.")]
	public string Address
	{
		get
		{
			return address;
		}
		set
		{
			address = value;
		}
	}
}
