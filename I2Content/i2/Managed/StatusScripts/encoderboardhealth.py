clr.AddReference("libtsiiencodernet")
clr.AddReference("TWC.Util")
clr.AddReference("System")

from TWC.Util.Logging import Log
from System import String
from TWC.TsiiEncoder import Encoder

def Run(doc):
	
	root = doc.CreateElement("EncoderBoardHealth")	
	encoder = Encoder()
	
	try:
		healthDoc = encoder.GetHealth()

		if healthDoc != "":
			
			healthDocXml = "<data>" + healthDoc + "</data>"
			d = XmlDocument()
			
			try:	
				d.LoadXml(healthDocXml)
			
			except:
				Log.Error("Error retreiving Encoder BoardHealth. Will wrap in extra CData.")
				healthDocXml = "<data><![CDATA[" + healthDoc.Replace("]]>", "]>") + "]]></data>"
				d.LoadXml(healthDocXml)
			
			root.AppendChild(doc.ImportNode(d.DocumentElement, True))
			doc.DocumentElement.AppendChild(root)
		else:
			doc.DocumentElement.AppendChild(root)
	finally:
		encoder.Dispose()