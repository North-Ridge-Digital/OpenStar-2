using System.Collections.Generic;
using System.Reflection;
using System;
using TWC.Util.JobProcessor.JobFactories;
using TWC.Util.JobProcessor;

namespace TWC.I2.JobFactory
{
	public class JobFuncFactoryReflection : IJobFactory
	{

		public IEnumerable<JobSpecification> Make(string workRequest)
		{
			if (!jobs.ContainsKey(workRequest))
			{
				return emptyList;
			}
			return jobs[workRequest].Make(workRequest);
		}
		private static readonly List<JobSpecification> emptyList = new List<JobSpecification>(0);

		private Dictionary<string, IJobFactory> jobs = new Dictionary<string, IJobFactory>();

		public JobFuncFactoryReflection(List<string> assemblyList)
		{
			List<Assembly> aList = new List<Assembly>();
			foreach (string assembly in assemblyList)
			{
				aList.Add(Assembly.LoadFile(assembly));
			}
			foreach (Assembly a in aList)
			{
				Type[] types = a.GetTypes();
				foreach (Type t in types)
				{
					MethodInfo[] methods = t.GetMethods();
					foreach (MethodInfo m in methods)
					{
						object[] customAttributes = m.GetCustomAttributes(typeof(JobFactoryAttribute), inherit: false);
						foreach (object attribute in customAttributes)
						{
							List<JobFuncFactory.FunctionParamDef> argList = new List<JobFuncFactory.FunctionParamDef>();
							ParameterInfo[] parameters = m.GetParameters();
							foreach (ParameterInfo p in parameters)
							{
								object[] customAttributes2 = p.GetCustomAttributes(typeof(JobFuncParameterAttribute), inherit: false);
								foreach (object pp in customAttributes2)
								{
									JobFuncParameterAttribute arg = (JobFuncParameterAttribute)pp;
									argList.Add(new JobFuncFactory.FunctionParamDef
									{
										name = char.ToUpper(p.Name[0]) + p.Name.Substring(1),
										type = p.ParameterType,
										dflt = arg.Default
									});
								}
							}
							JobFactoryAttribute jfa = (JobFactoryAttribute)attribute;
							JobFuncFactory jff = new JobFuncFactory();
							jff.AddClassFactory(jfa.JobQueue.ToString(), m, argList);
							jobs.Add(jfa.JobName, jff);
						}
					}
				}
			}
		}
	}
}
