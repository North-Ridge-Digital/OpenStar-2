<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
xmlns:msxsl="urn:schemas-microsoft-com:xslt"
xmlns:user="urn:my-scripts">

<msxsl:script language="C#" implements-prefix="user">
    <![CDATA[

    public static string getExpirationTime()
    {
        return DateTime.UtcNow.AddMinutes(10).ToString("yyyyMMddHHmm");
    }
    
    ]]>
</msxsl:script>

</xsl:stylesheet>