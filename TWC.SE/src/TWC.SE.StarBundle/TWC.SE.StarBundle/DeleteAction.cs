namespace TWC.SE.StarBundle;

public class DeleteAction : FileAction
{
	public DeleteAction()
	{
		base.FileActionType = "Delete";
	}

	protected DeleteAction(DeleteAction action)
		: base(action)
	{
	}

	public override FileAction Clone()
	{
		return new DeleteAction(this);
	}
}
