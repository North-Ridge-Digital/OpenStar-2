<xsl:stylesheet xmlns:xsl="http://www.w3.org/1999/XSL/Transform" version="1.0">
<xsl:output method="text" encoding="iso-8859-1" />

<xsl:param name="Type">undef</xsl:param>

<xsl:template match="DataViewDescriptor">
	<xsl:value-of select="$Type"/> = {
<xsl:for-each select="Field | ConstField | PyField">		string <xsl:value-of select="Name"/>;<xsl:text>		// </xsl:text>
<xsl:if test="name() = 'ConstField'"><xsl:text>Const</xsl:text>
</xsl:if>
  <xsl:if test="name() = 'PyField'">
    <xsl:text>Python-generated</xsl:text>
</xsl:if>
<xsl:value-of select="Path"/><xsl:text>
</xsl:text>
</xsl:for-each>
		string #misc_1;
		string #misc_2;
		string #misc_3;
		string #misc_4;
		string #misc_5;
		string #misc_6;
		string #misc_7;
		string #misc_8;
		string #misc_9;
		string #misc_10;
		string #misc_11;
		string #misc_12;
		string #misc_13;
		string #misc_14;
		string #misc_15;
		string #misc_16;
		string #misc_17;
		string #misc_18;
		string #misc_19;
		string #misc_20;
		string #misc_21;
		string #misc_22;
		string #misc_23;
		string #misc_24;
		string #misc_25;
	};
</xsl:template>

</xsl:stylesheet>
