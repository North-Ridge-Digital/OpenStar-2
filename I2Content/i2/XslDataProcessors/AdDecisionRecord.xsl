<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:msxsl="urn:schemas-microsoft-com:xslt"
	xmlns:DataFormat="urn:DataFormat">

  <xsl:template match="AdDecisionRecord">
  
    <Data type="AdDecisionRecord">
      <xsl:for-each select="DecisionRecord">
        <AdDecisionRecord>
          <Key>
            <xsl:value-of select="HeadendId"/>
            <xsl:text>-</xsl:text>
            <xsl:value-of select="TagInstanceId"/>
          </Key>
          <xsl:apply-templates/>
        </AdDecisionRecord>
      </xsl:for-each>
    </Data>
    
  </xsl:template>
 
  <!-- Remove nodes we don't need -->
  <xsl:template match="DecisionRecord">
  </xsl:template>

  <!-- Copy everything else -->
  <xsl:template match="@*|node()">
    <xsl:copy>
      <xsl:apply-templates select="@*|node()"/>
    </xsl:copy>
  </xsl:template>

</xsl:stylesheet>

