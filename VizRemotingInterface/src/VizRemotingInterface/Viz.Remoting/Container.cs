using System.Collections.Generic;

namespace Viz.Remoting;

public abstract class Container : Base
{
	public enum TargetLocation
	{
		Next,
		Previous,
		Down,
		Up
	}

	public abstract bool Edited { get; set; }

	public abstract bool Active { get; set; }

	public abstract bool Show { get; set; }

	public abstract string Name { get; set; }

	public abstract Container Next { get; }

	public abstract Container Previous { get; }

	public abstract Container Up { get; }

	public abstract Container Down { get; }

	public abstract Container ForceUp { get; }

	public abstract Container ForceDown { get; }

	public abstract Position Position { get; set; }

	public abstract Rotation Rotation { get; set; }

	public abstract Scaling Scaling { get; set; }

	public abstract Center Center { get; set; }

	public abstract Alpha Alpha { get; set; }

	public abstract Key Key { get; set; }

	public abstract Material Material { get; set; }

	public abstract Geometry Geometry { get; set; }

	public abstract Texture Texture { get; set; }

	public abstract Projector Projector { get; set; }

	public abstract ProjectionTarget ProjectionTarget { get; set; }

	public abstract Expert Expert { get; set; }

	public abstract Mask Mask { get; set; }

	public abstract MaskTarget MaskTarget { get; set; }

	public abstract ClipperTarget ClipperTarget { get; set; }

	public abstract WindowMask WindowMask { get; set; }

	public abstract GeoReference GeoReference { get; set; }

	public abstract ContainerFx ContainerFx { get; set; }

	public abstract bool AlphaActive { get; set; }

	public abstract bool KeyActive { get; set; }

	public abstract bool GeometryActive { get; set; }

	public abstract bool ExpertActive { get; set; }

	public abstract bool MaskActive { get; set; }

	public abstract bool MaskTargetActive { get; set; }

	public abstract bool ClipperTargetActive { get; set; }

	public abstract bool WindowMaskActive { get; set; }

	public abstract bool GeoReferenceActive { get; set; }

	public abstract bool ContainerFxActive { get; set; }

	public abstract Vector3f AbsolutePosition { get; }

	public abstract Vector3f AbsoluteRotation { get; }

	public abstract Vector3f AbsoluteScaling { get; }

	public abstract Matrix4x4 Transformation { get; set; }

	public abstract Matrix4x4 TransformationInverse { get; }

	public abstract IEnumerable<Function> Functions { get; }

	public abstract bool Open { get; }

	public abstract Container CreateNext();

	public abstract Container CreatePrevious();

	public abstract Container CreateDown();

	public abstract void DeleteFromTree();

	public abstract void DeleteChildrenFromTree();

	public abstract void Move(Container target, TargetLocation where);

	public abstract void Copy(Container target, TargetLocation where);

	public abstract void Copy(Container target);

	public abstract GeoReference GetClosestGeoReference(bool searchTree);

	public abstract void SetTexture(int id, Texture texture);

	public abstract Texture GetTexture(int id);

	public abstract Function GetFunction(string name);

	public abstract Function CreateFunction(string name);

	public abstract bool DeleteFunction(string name);

	public abstract bool DeleteFunction(Function func);
}
