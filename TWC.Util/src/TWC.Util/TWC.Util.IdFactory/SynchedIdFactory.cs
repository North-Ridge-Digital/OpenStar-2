using System;

namespace TWC.Util.IdFactory;

public class SynchedIdFactory : DisposableIdFactoryBase
{
	[DisposableItem]
	private IIdFactory factory;

	public SynchedIdFactory(IIdFactory baseFactory)
	{
		factory = baseFactory;
		SetDetails("SynchedIdFactory({0})", baseFactory.Name);
	}

	protected override void DisposeManaged()
	{
		if (factory != null && factory is IDisposable)
		{
			(factory as IDisposable).Dispose();
		}
	}

	public override uint GetNext()
	{
		lock (factory)
		{
			return factory.GetNext();
		}
	}
}
