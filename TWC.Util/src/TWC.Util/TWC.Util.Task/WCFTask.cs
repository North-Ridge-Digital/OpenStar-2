using System;
using System.Collections.Generic;
using System.ServiceModel;
using System.ServiceModel.Channels;
using System.ServiceModel.Description;
using TWC.Util.Logging;

namespace TWC.Util.Task;

public class WCFTask : AbstractTask
{
	public class EndPointDefinition
	{
		public string Address { get; set; }

		public Binding Binding { get; set; }

		public IEnumerable<IEndpointBehavior> EndpointBehaviors { get; set; }
	}

	private readonly ServiceHost svcHost;

	private WCFTask(Type serviceType)
	{
		svcHost = new ServiceHost(serviceType);
	}

	public WCFTask(Type serviceType, Type serviceInterface, string address, Binding binding)
		: this(serviceType)
	{
		EndPointDefinition item = new EndPointDefinition
		{
			Address = address,
			Binding = binding,
			EndpointBehaviors = null
		};
		Init(serviceInterface, new List<EndPointDefinition> { item });
	}

	public WCFTask(Type serviceType, Type serviceInterface, IEnumerable<EndPointDefinition> endPointDefinitions)
		: this(serviceType)
	{
		Init(serviceInterface, endPointDefinitions);
	}

	public override void Start()
	{
		base.Start();
		svcHost.Open();
		Log.Info("Service {0} is open", svcHost.Description.Name);
		SignalStart();
	}

	public override void Stop()
	{
		if (svcHost.State != CommunicationState.Closed && svcHost.State != CommunicationState.Closing && svcHost.State != CommunicationState.Faulted)
		{
			Log.Info("Service {0} is closing", svcHost.Description.Name);
			svcHost.Close();
		}
		base.Stop();
		SignalStop();
	}

	private void Init(Type serviceInterface, IEnumerable<EndPointDefinition> endPointDefinitions)
	{
		try
		{
			SetExceptionDetailBehavior();
			foreach (EndPointDefinition endPointDefinition in endPointDefinitions)
			{
				ServiceEndpoint serviceEndpoint = svcHost.AddServiceEndpoint(serviceInterface, endPointDefinition.Binding, new Uri(endPointDefinition.Address));
				if (endPointDefinition.EndpointBehaviors == null)
				{
					continue;
				}
				foreach (IEndpointBehavior endpointBehavior in endPointDefinition.EndpointBehaviors)
				{
					serviceEndpoint.Behaviors.Add(endpointBehavior);
				}
			}
		}
		catch (CommunicationException ex)
		{
			Log.Warning(ex.Message);
		}
	}

	private void SetExceptionDetailBehavior()
	{
		bool flag = false;
		foreach (IServiceBehavior behavior in svcHost.Description.Behaviors)
		{
			if (behavior is ServiceDebugBehavior serviceDebugBehavior)
			{
				serviceDebugBehavior.IncludeExceptionDetailInFaults = true;
				flag = true;
			}
		}
		if (!flag)
		{
			ServiceDebugBehavior serviceDebugBehavior2 = new ServiceDebugBehavior();
			serviceDebugBehavior2.IncludeExceptionDetailInFaults = true;
			svcHost.Description.Behaviors.Add(serviceDebugBehavior2);
		}
	}
}
