using System;
using System.Net;
using System.ServiceModel.Web;

namespace TWC.Util;

public class WebContext
{
	public static string GetQueryString(string parmName)
	{
		return GetQueryString(parmName, string.Empty, isRequired: false);
	}

	public static string GetQueryString(string parmName, string defaultValue)
	{
		return GetQueryString(parmName, defaultValue, isRequired: false);
	}

	public static string GetRequiredQueryString(string parmName)
	{
		return GetQueryString(parmName, string.Empty, isRequired: true);
	}

	public static string GetQueryString(string parmName, string defaultValue, bool isRequired)
	{
		if (WebOperationContext.Current == null)
		{
			throw new InvalidOperationException("WebOperationContext is null");
		}
		string text = WebOperationContext.Current.IncomingRequest.UriTemplateMatch.QueryParameters[parmName];
		if (isRequired && string.IsNullOrEmpty(text))
		{
			SetBadRequest($"Missing required query parameter \"{parmName}\"");
		}
		else if (text == null)
		{
			text = defaultValue;
		}
		return text;
	}

	private static void SetBadRequest(string description)
	{
		if (WebOperationContext.Current != null)
		{
			WebOperationContext.Current.OutgoingResponse.StatusDescription = description;
			WebOperationContext.Current.OutgoingResponse.StatusCode = HttpStatusCode.BadRequest;
			WebOperationContext.Current.OutgoingResponse.SuppressEntityBody = true;
		}
		throw new ArgumentException(description);
	}
}
