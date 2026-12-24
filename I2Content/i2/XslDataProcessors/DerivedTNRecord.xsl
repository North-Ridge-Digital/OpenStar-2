<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:msxsl="urn:schemas-microsoft-com:xslt"
	xmlns:DataFormat="urn:DataFormat">

  <xsl:template match="TNRecord">
    <Data type="DerivedTNRecord">
        <xsl:apply-templates/>
    </Data>
  </xsl:template>  

  <xsl:template match="incidents">
    <xsl:for-each select="incident">
      <DerivedTNRecord>
        <xsl:copy>
          <xsl:apply-templates/>
        </xsl:copy>
      </DerivedTNRecord>
    </xsl:for-each>
  </xsl:template>

  <!-- Remove nodes we don't need -->
  <xsl:template match="metadata|incidents/incident/class">
  </xsl:template>

  <!-- Copy everything else -->
  <xsl:template match="@*|node()">
    <xsl:copy>
      <xsl:apply-templates select="@*|node()"/>
    </xsl:copy>
  </xsl:template>

</xsl:stylesheet>

