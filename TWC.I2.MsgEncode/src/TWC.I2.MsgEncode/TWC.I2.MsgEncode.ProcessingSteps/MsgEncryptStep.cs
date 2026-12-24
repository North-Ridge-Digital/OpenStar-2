using System.IO;
using System.Security.Cryptography;
using System.Xml;
using TWC.Util;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class MsgEncryptStep : MsgDecryptEncryptBase, IMsgEncodeStep
{
	public string Tag => "EncryptedMsg";

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		SymmetricAlgorithm symmetricAlgorithm = algorithm;
		symmetricAlgorithm.Key = password;
		symmetricAlgorithm.IV = iv;
		string tempFileName = Toolbox.GetTempFileName("encrypt");
		FileStream fileStream = new FileStream(payloadFile, FileMode.Open);
		CryptoStream cryptoStream = new CryptoStream(new FileStream(tempFileName, FileMode.OpenOrCreate), symmetricAlgorithm.CreateEncryptor(), CryptoStreamMode.Write);
		try
		{
			Toolbox.CopyStream(fileStream, cryptoStream);
			return tempFileName;
		}
		finally
		{
			fileStream.Close();
			cryptoStream.Close();
		}
	}
}
