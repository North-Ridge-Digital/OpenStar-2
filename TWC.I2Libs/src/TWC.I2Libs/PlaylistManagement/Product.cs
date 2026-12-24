using System.Collections.Generic;

namespace TWC.I2.PlaylistManagement
{
	public class Product
	{

		public bool isCompatible(string prodName)
		{
			bool result = true;
			if (plProps != null)
			{
				result = !plProps.containsExclusiveProduct(prodName);
			}
			return result;
		}

		public override string ToString()
		{
			return "Product(Name:" + name + ", DisplayName:" + (displayName ?? "null") + ", Duration:" + duration + ",ScenePath:" + (scenePath ?? "null") + ", BucketOrder:" + bucketOrder + ", Iteration=" + iteration + ((plProps != null) ? (" " + plProps.ToString()) : "");
		}
		private string name;

		private string displayName = "";

		private int bucketOrder = int.MaxValue;

		private int iteration;

		private long duration;

		private string scenePath;

		private List<DataRef> sceneDataRefs = new List<DataRef>();

		private PlaylistProperties plProps;

		private ProductConfig config;

		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		public string DisplayName
		{
			get
			{
				return displayName;
			}
			set
			{
				displayName = value;
			}
		}

		public int BucketOrder
		{
			get
			{
				return bucketOrder;
			}
			set
			{
				bucketOrder = value;
			}
		}

		public int Iteration
		{
			get
			{
				return iteration;
			}
			set
			{
				iteration = value;
			}
		}

		public long Duration
		{
			get
			{
				return duration;
			}
			set
			{
				duration = value;
			}
		}

		public string ScenePath
		{
			get
			{
				return scenePath;
			}
			set
			{
				scenePath = value;
			}
		}

		public List<DataRef> SceneDataRefs => sceneDataRefs;

		public PlaylistProperties PlProps
		{
			get
			{
				return plProps;
			}
			set
			{
				plProps = value;
			}
		}

		public ProductConfig Config
		{
			get
			{
				return config;
			}
			set
			{
				config = value;
			}
		}

		public bool HideInTransition
		{
			get
			{
				if (iteration > 0)
				{
					return plProps.OnlyShowInTransitionOnce;
				}
				return false;
			}
		}

		public Product()
		{
		}

		public Product(Product p, int iteration)
		{
			name = p.Name;
			displayName = p.DisplayName;
			duration = p.Duration;
			scenePath = p.ScenePath;
			sceneDataRefs = p.SceneDataRefs;
			plProps = p.PlProps;
			config = p.Config;
			bucketOrder = p.BucketOrder;
			this.iteration = iteration;
		}
	}
}
