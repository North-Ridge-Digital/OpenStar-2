namespace TWC.SE.StarBundle;

public class AddAction : FileAction
{
	public AddAction()
	{
		base.FileActionType = "Add";
	}

	protected AddAction(AddAction action)
		: base(action)
	{
	}

	public override FileAction Clone()
	{
		return new AddAction(this);
	}
}
