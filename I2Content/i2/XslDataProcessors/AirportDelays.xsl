<?xml version="1.0" encoding="utf-8"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:msxsl="urn:schemas-microsoft-com:xslt"
	xmlns:user="urn:my-scripts"
	xmlns:DataFormat="urn:DataFormat">

  <xsl:template match="AirportDelays">
    <Data type="AirportDelays">
      <AirportDelays>
        <xsl:apply-templates select="metadata"/>
        <xsl:apply-templates select="airport_result"/>
      </AirportDelays>        
    </Data>
  </xsl:template>  

  <xsl:template match="airport_result">
          <xsl:apply-templates/>
  </xsl:template>

  <xsl:template match="metadata">
      <key>
          <xsl:value-of select="airport_code"/>
      </key>
  </xsl:template>
  
  <!-- Remove nodes we don't need -->
  <xsl:template match="class|expire_time_gmt|source">
  </xsl:template>

  <!-- Copy everything else -->
  <xsl:template match="@*|node()">
    <xsl:copy>
      <xsl:apply-templates select="@*|node()"/>
    </xsl:copy>
  </xsl:template>

</xsl:stylesheet>

