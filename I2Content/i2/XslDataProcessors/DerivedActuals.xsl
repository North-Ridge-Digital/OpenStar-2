<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:DataFormat="urn:DataFormat">

<xsl:template match="ACRecord">
<Data>
	<DerivedActualsRecord>
		<xsl:apply-templates/>
	</DerivedActualsRecord>
</Data>
</xsl:template>

<xsl:template match="ACHdr">   
    <ACHdr>
	    <xsl:apply-templates/>
	    <xsl:variable name="date"><xsl:value-of select="concat(substring(ACobsDt,5,4),substring(ACobsDt,1,2),substring(ACobsDt,3,2))"/></xsl:variable>
	
	    <key><xsl:value-of select="ACid"/>-<xsl:value-of select="$date"/></key>    
    </ACHdr>
</xsl:template>

<!-- Copy everything else -->
<xsl:template match="@*|node()">
  <xsl:copy>
    <xsl:apply-templates select="@*|node()"/>
  </xsl:copy>
</xsl:template>

</xsl:stylesheet>
