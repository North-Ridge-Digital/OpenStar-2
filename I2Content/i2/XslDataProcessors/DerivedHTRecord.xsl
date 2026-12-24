<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:msxsl="urn:schemas-microsoft-com:xslt"
	xmlns:user="urn:my-scripts"
	xmlns:DataFormat="urn:DataFormat">

  <xsl:template match="HTRecord">
    <Data type="DerivedHTRecord">
      <DerivedHTRecord>
          <index>9999</index>
          <xsl:apply-templates/>
      </DerivedHTRecord>
    </Data>
  </xsl:template>

  <!-- Copy everything else -->
  <xsl:template match="@*|node()">
    <xsl:copy>
      <xsl:apply-templates select="@*|node()"/>
    </xsl:copy>
  </xsl:template>

</xsl:stylesheet>

