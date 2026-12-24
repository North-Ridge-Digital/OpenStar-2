using System.Collections.Generic;
using System.DirectoryServices.AccountManagement;
using System.Linq;
using System;

namespace ShellDotNet
{
	internal class Authentication
	{
		private PrincipalContext pc = new PrincipalContext(ContextType.Machine);

		internal AuthContext IsAuthenticated(string name, string password)
		{
			AuthContext authContext = new AuthContext();
			authContext.Authenticated = Validate(name, password);
			return authContext;
		}

		private bool Validate(string name, string password)
		{
			bool validated = false;
			try
			{
				validated = pc.ValidateCredentials(name, password);
			}
			catch
			{
			}
			return validated;
		}

		internal AuthContext GetCurrentUserGroups()
		{
			UserPrincipal user = UserPrincipal.FindByIdentity(pc, Environment.UserName);
			if (user != null)
			{
				PrincipalSearchResult<Principal> groups = user.GetAuthorizationGroups();
				List<string> userGroups = groups.Select((Principal g) => g.Name).ToList();
				AuthContext authContext = new AuthContext();
				authContext.Groups = userGroups;
				return authContext;
			}
			return null;
		}
	}
}
