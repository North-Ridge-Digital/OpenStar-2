namespace TWC.Util.IdFactory;

public abstract class IdFactoryBase : Describable, IIdFactory, IDescribable
{
	public abstract uint GetNext();
}
