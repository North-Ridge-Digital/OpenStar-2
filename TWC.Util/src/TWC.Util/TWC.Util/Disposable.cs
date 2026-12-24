using System;

namespace TWC.Util;

public class Disposable : IDisposable
{
	private bool disposed;

	private bool Disposed => disposed;

	~Disposable()
	{
		DoDispose(disposing: false);
	}

	public void Dispose()
	{
		DoDispose(disposing: true);
		GC.SuppressFinalize(this);
	}

	public void AssertNotDisposed()
	{
		if (disposed)
		{
			throw new ObjectDisposedException(null);
		}
	}

	protected virtual void Dispose(bool disposing)
	{
		if (disposing)
		{
			DisposeManaged();
		}
		DisposeUnmanaged();
	}

	protected virtual void DisposeManaged()
	{
	}

	protected virtual void DisposeUnmanaged()
	{
	}

	private void DoDispose(bool disposing)
	{
		if (!disposed)
		{
			Dispose(disposing);
			disposed = true;
		}
	}
}
