using System;

namespace TWC.Util.IdFactory;

public abstract class DisposableIdFactoryBase : IdFactoryBase, IDisposable
{
	private bool disposed;

	public void Dispose()
	{
		Dispose(disposing: true);
		GC.SuppressFinalize(this);
	}

	protected virtual void Dispose(bool disposing)
	{
		if (!disposed)
		{
			if (disposing)
			{
				DisposeManaged();
			}
			DisposeUnmanaged();
			disposed = true;
		}
	}

	protected virtual void DisposeManaged()
	{
		DisposableHelper.DisposeOfManagedDisposableItems(this);
	}

	protected virtual void DisposeUnmanaged()
	{
	}
}
