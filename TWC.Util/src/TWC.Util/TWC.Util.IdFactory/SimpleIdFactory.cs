namespace TWC.Util.IdFactory;

public class SimpleIdFactory : IdFactoryBase
{
	private uint current;

	public SimpleIdFactory()
		: this(1u)
	{
	}

	public SimpleIdFactory(uint initialValue)
	{
		current = initialValue;
		SetDetails("SimpleIdFactory({0})", initialValue);
	}

	public override uint GetNext()
	{
		return current++;
	}
}
