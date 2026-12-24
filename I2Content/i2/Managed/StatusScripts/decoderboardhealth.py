clr.AddReference("libtsiinet")
clr.AddReference("TWC.Util")
clr.AddReference("System")

from TWC.Util.Logging import Log
from TWC.Tsii import Board
from TWC.Tsii import Permissions
from System import String

def Run(doc):
	
	root = doc.CreateElement("DecoderBoardHealth")	
	board = Board(Permissions.Status)
	
	try:
		healthDoc = board.GetHealth()

		if healthDoc != "":
			
			healthDocXml = "<data>" + healthDoc + "</data>"
			d = XmlDocument()
			
			try:	
				d.LoadXml(healthDocXml)
			
			except:
				Log.Error("Error retreiving Decoder BoardHealth, Malformed xml. Will wrap in extra CData.")
				healthDocXml = "<data><![CDATA[" + healthDoc.Replace("]]>", "]>") + "]]></data>"
				d.LoadXml(healthDocXml)
				
			root.AppendChild(doc.ImportNode(d.DocumentElement, True))
			doc.DocumentElement.AppendChild(root)
				
		else:
			doc.DocumentElement.AppendChild(root)
	finally:
		board.Dispose()