<?xml version="1.0" encoding="UTF-8" ?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
  <xsl:output method="text"/>

<xsl:template match="/assembly">
<xsl:text>
</xsl:text>	
<xsl:apply-templates select="jobs/job" />
</xsl:template>

<xsl:template match="job">
<xsl:value-of select="@name"/>:
<xsl:value-of select="@summary"/>
<xsl:if test="count(param) &gt; 0">

Arguments:
<xsl:apply-templates select="param" />
</xsl:if>
Work Request(s):
<xsl:apply-templates select="workRequest" />
<xsl:text>

</xsl:text>
</xsl:template>

<xsl:template match="param">
  <xsl:text>		</xsl:text><xsl:value-of select="@name"/><xsl:text>   </xsl:text><xsl:value-of select="@type"/><xsl:text>   </xsl:text><xsl:value-of select="."/>
<xsl:text>
</xsl:text>
</xsl:template>


<xsl:template match="workRequest">
  <xsl:text>		</xsl:text><xsl:value-of select="@name"/>()  [<xsl:value-of select="@queue"/>]
</xsl:template>
	
</xsl:stylesheet>
