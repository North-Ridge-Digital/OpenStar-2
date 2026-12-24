<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:msxsl="urn:schemas-microsoft-com:xslt"
	xmlns:DataFormat="urn:DataFormat">

  <xsl:template match="TFRecord">
    <Data type="DerivedTFRecord">
        <xsl:apply-templates/>
    </Data>
  </xsl:template>  

  <xsl:template match="key_routes">
    <xsl:for-each select="key_route">
      <DerivedTFRecord>
		<xsl:copy>
			<xsl:apply-templates/>
		</xsl:copy>
	  </DerivedTFRecord>
    </xsl:for-each>
  </xsl:template>

  <!-- Remove nodes we don't need -->
  <xsl:template match="metadata|key_routes/key_route/class">
  </xsl:template>

  <!-- Copy everything else -->
  <xsl:template match="@*|node()">
    <xsl:copy>
      <xsl:apply-templates select="@*|node()"/>
    </xsl:copy>
  </xsl:template>

</xsl:stylesheet>

