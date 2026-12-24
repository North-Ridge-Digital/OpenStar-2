using System.Collections.Generic;
using System.Collections;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
using System.Xml;
using System;
using TWC.I2.Util.ImageConfig;
using TWC.I2.Util;
using TWC.SE.Util;
using TWC.Util.Logging;
using imagesmooth2;

namespace TWC.I2.PlaylistManagement
{
	internal class ImageCutter
	{
		[DllImport("user32.dll", EntryPoint = "loadColorValuesIfChanged", SetLastError = true)]
		private static extern int loadColorValuesWhenChanged();

		public static bool loadColorValuesIfChanged()
		{
			bool status = false;
			try
			{
				int newColorStatus = SmoothImage.loadColorValuesIfChanged();
				Log.Debug("CheckForNewColorValues() newColorStatus - {0}", newColorStatus);
				if (newColorStatus < 0)
				{
					int win32error = Marshal.GetLastWin32Error();
					string errorString = ((win32error <= 0) ? ConvertColorValuesErrorIdToString(newColorStatus) : new Win32Exception(Marshal.GetLastWin32Error()).Message);
					Log.Error("CheckForNewColorValues() ColorValues.xml Error: {0}", errorString);
				}
				else if (newColorStatus == 1)
				{
					status = true;
				}
			}
			catch (Exception ex)
			{
				Log.Error("CheckForNewColorValues() Caught Error: {0}", ex.Message);
			}
			Log.Debug("Precipitation Color Values {0} changed.", status ? "have" : "have not");
			return status;
		}

		private static string ConvertColorValuesErrorIdToString(int errorCode)
		{
			string[] errorNames = new string[20]
			{
				"XML_SUCCESS", "XML_NO_ATTRIBUTE", "XML_WRONG_ATTRIBUTE_TYPE", "XML_ERROR_FILE_NOT_FOUND", "XML_ERROR_FILE_COULD_NOT_BE_OPENED", "XML_ERROR_FILE_READ_ERROR", "XML_ERROR_ELEMENT_MISMATCH", "XML_ERROR_PARSING_ELEMENT", "XML_ERROR_PARSING_ATTRIBUTE", "XML_ERROR_IDENTIFYING_TAG",
				"XML_ERROR_PARSING_TEXT", "XML_ERROR_PARSING_CDATA", "XML_ERROR_PARSING_COMMENT", "XML_ERROR_PARSING_DECLARATION", "XML_ERROR_PARSING_UNKNOWN", "XML_ERROR_EMPTY_DOCUMENT", "XML_ERROR_MISMATCHED_ELEMENT", "XML_ERROR_PARSING", "XML_CAN_NOT_CONVERT_TEXT", "XML_NO_TEXT_NODE"
			};
			int errorId = errorCode * -1;
			if (errorId > errorNames.Length)
			{
				return "Unknown Error number: " + errorId;
			}
			return errorNames[errorId];
		}

		public static void CutImages(Dictionary<string, DataRef> mDict)
		{
			Log.Debug("CutImages() processing started.");
			Dictionary<string, string> imgDict = new Dictionary<string, string>();
			try
			{
				using SEThreadPool myThreads = new SEThreadPool(Config.MaxImageCuts);
				bool colorsChanged = loadColorValuesIfChanged();
				foreach (DataRef r in mDict.Values)
				{
					bool refreshImageColor = colorsChanged && r.ImageSeq.Type == "Radar";
					XmlNodeList nodes = r.Data.SelectNodes("LocalImageSequence/Images/Image");
					if (nodes == null)
					{
						continue;
					}
					foreach (XmlNode n in nodes)
					{
						string destPath = n.Attributes.GetNamedItem("path").InnerText;
						if (refreshImageColor || !File.Exists(destPath))
						{
							ImageCutterParams settings = new ImageCutterParams();
							settings.ImageSequenceDef = r.ImageSeq;
							string inputPath = Path.Combine(Config.ImageRoot + "\\" + r.SubType + "." + r.ImageSeq.Area, Path.GetFileName(destPath));
							if (!imgDict.ContainsKey(inputPath))
							{
								settings.ImageFileName = inputPath;
								imgDict.Add(inputPath, inputPath);
							}
							else
							{
								settings.ImageFileName = imgDict[inputPath];
							}
							settings.OutputFileName = destPath;
							float[] cp = ConvertCenterPoint(r.ResolvedKey);
							settings.CenterPointLong = cp[0];
							settings.CenterPointLat = cp[1];
							settings.HorizontalDistance = cp[2];
							settings.FullImageLowerLeftLong = r.ImageSeq.LowerLeftLong;
							settings.FullImageLowerLeftLat = r.ImageSeq.LowerLeftLat;
							settings.FullImageUpperRightLong = r.ImageSeq.UpperRightLong;
							settings.FullImageUpperRightLat = r.ImageSeq.UpperRightLat;
							settings.FullImageWidth = r.ImageSeq.ImageWidth;
							settings.FullImageHeight = r.ImageSeq.ImageHeight;
							settings.OnScreenWHRatio = r.MapWHRatio;
							settings.FinalWidthPixels = r.MapWidth;
							settings.FinalHeightPixels = r.MapHeight;
							settings.VerticalAdjustment = r.ImageSeq.VerticalAdjustment;
							if (r.ImageSeq.Type == "Radar")
							{
								settings.ImageType = ImageCutterParams.IMAGE_TYPE.RADAR;
							}
							else if (r.ImageSeq.Type == "SatRad")
							{
								settings.ImageType = ImageCutterParams.IMAGE_TYPE.RADSAT;
							}
							else if (r.ImageSeq.Type == "Satellite")
							{
								settings.ImageType = ImageCutterParams.IMAGE_TYPE.SATELLITE;
							}
							OnDemandImageCutter cutter = new OnDemandImageCutter();
							myThreads.Add(cutter.Process, settings);
						}
						else
						{
							Log.Debug("CutImages() processing not needed for {0}", destPath);
						}
					}
				}
			}
			catch (OutOfMemoryException ex)
			{
				Log.Error("Exiting due to out of memory during map cutting", ex);
				Log.AsyncWaitTillDone(1000);
				Environment.Exit(1);
				Log.Error("Failed to exit", ex);
				throw;
			}
			catch (Exception ex2)
			{
				Log.Error($"Error cutting maps - {ex2.Message}", ex2);
				foreach (DictionaryEntry datum in ex2.Data)
				{
					if (datum.Value is Exception innerE)
					{
						Log.Error($"Error cutting maps - {innerE.Message}", innerE);
						if (innerE.GetType().IsAssignableFrom(typeof(OutOfMemoryException)))
						{
							Log.Error("Exiting due to out of memory during map cutting", innerE);
							Log.AsyncWaitTillDone(1000);
							Environment.Exit(1);
							Log.Error("Failed to exit");
							throw innerE;
						}
					}
				}
			}
			Log.Debug("CutImages() processing completed.");
		}

		public static float[] ConvertCenterPoint(string centerPoint)
		{
			float[] result = new float[3];
			if (centerPoint != null)
			{
				string[] vals = centerPoint.Split('-');
				vals[0] = vals[0].Replace('W', '-');
				vals[0] = vals[0].Replace('E', ' ');
				result[0] = float.Parse(vals[0]);
				vals[1] = vals[1].Replace('N', ' ');
				vals[1] = vals[1].Replace('S', '-');
				result[1] = float.Parse(vals[1]);
				result[2] = float.Parse(vals[2]);
			}
			return result;
		}
	}
}
