using System;

namespace TWC.Util.IdFactory;

public class RandomIdFactory : IdFactoryBase
{
	private Random rand;

	public RandomIdFactory()
	{
		rand = new Random();
		SetDetails("RandomIdFactory()");
	}

	public RandomIdFactory(int seadValue)
	{
		rand = new Random(seadValue);
		SetDetails("RandomIdFactory({0})", seadValue);
	}

	public override uint GetNext()
	{
		return (uint)rand.Next();
	}
}
