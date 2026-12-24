namespace TWC.SE.StarBundle;

public class UpdateAction : FileAction
{
	public UpdateAction()
	{
		base.FileActionType = "Update";
	}

	protected UpdateAction(UpdateAction action)
		: base(action)
	{
	}

	public override FileAction Clone()
	{
		return new UpdateAction(this);
	}
}
