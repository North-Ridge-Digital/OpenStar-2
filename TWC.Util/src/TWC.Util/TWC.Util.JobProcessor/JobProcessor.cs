using System;
using System.Collections.Generic;
using System.Linq;
using System.Threading;
using TWC.Util.IdFactory;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.Util.JobProcessor;

public sealed class JobProcessor : MarshalByRefObject, IJobProcessor, ITask, IDescribable
{
	private readonly Dictionary<string, JobQueue> queues = new Dictionary<string, JobQueue>();

	private readonly List<IJobFactory> factories = new List<IJobFactory>();

	private readonly IIdFactory idFactory;

	public string Name { get; set; }

	public string Description { get; set; }

	public string Details => $"JobProcessor({Name})";

	public IRequestDefaultsFactory Defaults { get; set; }

	public event TaskEvent Started;

	public event TaskEvent Stopped;

	public event ExceptionEvent Exception;

	public JobProcessor()
		: this(string.Empty, string.Empty, new SimpleIdFactory(), null)
	{
	}

	public JobProcessor(string name)
		: this(name, string.Empty, new SimpleIdFactory(), null)
	{
	}

	public JobProcessor(string name, string desc)
		: this(name, desc, new SimpleIdFactory(), null)
	{
	}

	public JobProcessor(string name, string desc, IIdFactory idFactory, IRequestDefaultsFactory defaults)
	{
		Name = name;
		Description = desc;
		this.idFactory = idFactory;
		if (Defaults == null)
		{
			Defaults = new NoDefaultsFactory();
		}
	}

	public override object InitializeLifetimeService()
	{
		return null;
	}

	public IJobQueue GetQueue(string qName)
	{
		return queues[qName];
	}

	public List<IJobQueue> GetQueues()
	{
		Dictionary<string, JobQueue>.ValueCollection values = queues.Values;
		List<IJobQueue> list = new List<IJobQueue>(values.Count);
		list.AddRange(values);
		return list;
	}

	public void AddJobQueue(string qName)
	{
		JobQueue value = new JobQueue(qName);
		queues.Add(qName, value);
	}

	public void AddJobQueue(string qName, ThreadPriority priority, bool useQGrouping = false)
	{
		JobQueue value = new JobQueue(qName, priority, useQGrouping);
		queues.Add(qName, value);
	}

	public void AddJobFactory(IJobFactory factory)
	{
		factories.Add(factory);
	}

	public void Enqueue(string jobName, string[] paramNames, string[] paramValues, bool isParallelJob)
	{
		Enqueue(WorkRequestFactory.Make(jobName, paramNames, paramValues, isParallelJob));
	}

	public void EnqueueJob(string workRequest, bool isParallelJob = false, Dictionary<string, string> propertyBag = null)
	{
		Enqueue(WorkRequestFactory.MakeListFromReqString(workRequest, isParallelJob, propertyBag));
	}

	public void EnqueueAndWait(string jobName, string[] paramNames, string[] paramValues, bool isParallelJob)
	{
		EnqueueAndWait(WorkRequestFactory.Make(jobName, paramNames, paramValues, isParallelJob));
	}

	public void EnqueueJobAndWait(string workRequest, bool isParallelJob = false, Dictionary<string, string> propertyBag = null)
	{
		EnqueueAndWait(WorkRequestFactory.MakeListFromReqString(workRequest, isParallelJob, propertyBag));
	}

	public void Enqueue(WorkRequest r)
	{
		ActOn(r, delegate(JobContext ctx)
		{
			queues[ctx.JobQueueName(includeSpecification: false)].Enqueue(ctx);
		});
	}

	public void Enqueue(IEnumerable<WorkRequest> reqs)
	{
		foreach (WorkRequest req in reqs)
		{
			Enqueue(req);
		}
	}

	public void EnqueueAndWait(WorkRequest r)
	{
		ActOn(r, delegate(JobContext ctx)
		{
			queues[ctx.JobQueueName(includeSpecification: false)].EnqueueAndWait(ctx);
		});
	}

	public void EnqueueAndWait(IEnumerable<WorkRequest> reqs)
	{
		foreach (WorkRequest req in reqs)
		{
			EnqueueAndWait(req);
		}
	}

	private void ActOn(WorkRequest r, Action<JobContext> action)
	{
		GenerateJobContexts(r).ForEach(action);
	}

	private ulong GetId()
	{
		lock (idFactory)
		{
			return idFactory.GetNext();
		}
	}

	private void MergeParameters(JobContext ctx, WorkRequest req)
	{
		Dictionary<string, string> source = Defaults.Get(req.JobName);
		foreach (KeyValuePair<string, string> item in source.Where((KeyValuePair<string, string> kvp) => ctx.Parameters.ContainsKey(kvp.Key)))
		{
			ctx.Parameters[item.Key] = item.Value;
		}
		foreach (KeyValuePair<string, string> parameter in req.Parameters)
		{
			ctx.Parameters[parameter.Key] = parameter.Value;
		}
		if (req.PropertyBag == null)
		{
			return;
		}
		foreach (KeyValuePair<string, string> item2 in req.PropertyBag.Where((KeyValuePair<string, string> p) => !ctx.Parameters.ContainsKey(p.Key)))
		{
			ctx.Parameters.Add(item2.Key, item2.Value);
		}
	}

	private JobContext CreateJobContext(WorkRequest req, JobSpecification jspec)
	{
		JobContext jobContext = new JobContext();
		jobContext.Id = GetId();
		jobContext.Job = jspec.Job;
		jobContext.WorkRequest = req.ToString();
		jobContext.Description = $"job {GetId()} {jspec.Job.Describe()}";
		jobContext.Processor = this;
		jobContext.IsParallel = req.IsParallel;
		JobContext jobContext2 = jobContext;
		jobContext2.SetJobSpecification(jspec);
		jobContext2.SetQueue(queues[jspec.JobQueue]);
		MergeParameters(jobContext2, req);
		return jobContext2;
	}

	private List<JobContext> GenerateJobContexts(WorkRequest wreq)
	{
		List<JobContext> list = new List<JobContext>();
		foreach (IJobFactory factory in factories)
		{
			try
			{
				IEnumerable<JobSpecification> enumerable = factory.Make(wreq.JobName);
				if (enumerable == null)
				{
					continue;
				}
				foreach (JobContext item in enumerable.Select((JobSpecification jobSpec) => CreateJobContext(wreq, jobSpec)))
				{
					item.Job.Init(item);
					list.Add(item);
				}
			}
			catch (Exception ex)
			{
				Log.Error("error generating job from work request {0}, factory ({1}) error: {2}", wreq, factory.GetType().Name, ex.ToString());
			}
		}
		if (list.Count > 0)
		{
			string text = list.Aggregate("", (string text2, JobContext j) => text2 + j.Id + " ");
			Log.Info("Generated job(s): {0}for WorkRequest '{1}'", text, wreq);
		}
		else
		{
			Log.Error("Failed to generate any job for WorkRequest '{0}'", wreq);
		}
		return list;
	}

	public void Start()
	{
		OnStart();
		foreach (JobQueue value in queues.Values)
		{
			Log.Info("starting job queue: {0}", value.Name);
			value.JobRunner.Start();
		}
	}

	public void Stop()
	{
		foreach (JobQueue value in queues.Values)
		{
			Log.Info("stopping job queue: {0}", value.Name);
			value.JobRunner.Stop();
		}
		OnStop();
	}

	private void OnStart()
	{
		this.Started?.Invoke(this);
	}

	private void OnStop()
	{
		this.Stopped?.Invoke(this);
	}

	private void OnException(Exception e)
	{
		this.Exception?.Invoke(this, e);
	}
}
