using System.IO;
using System.Security.Cryptography;
using System.Xml;
using TWC.Util;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class MsgDecryptStep : MsgDecryptEncryptBase, IMsgDecodeStep
{
	public string Tag => "EncryptedMsg";

	public string Decode(string payloadFile, XmlElement descriptor)
	{
		SymmetricAlgorithm symmetricAlgorithm = algorithm;
		symmetricAlgorithm.Key = password;
		symmetricAlgorithm.IV = iv;
		string tempFileName = Toolbox.GetTempFileName(MsgDecryptEncryptBase.TempFolder, "decrypt");
		CryptoStream cryptoStream = new CryptoStream(new FileStream(payloadFile, FileMode.Open), symmetricAlgorithm.CreateDecryptor(), CryptoStreamMode.Read);
		FileStream fileStream = new FileStream(tempFileName, FileMode.OpenOrCreate);
		try
		{
			Toolbox.CopyStream(cryptoStream, fileStream);
			return tempFileName;
		}
		finally
		{
			cryptoStream.Close();
			fileStream.Close();
		}
	}
}
