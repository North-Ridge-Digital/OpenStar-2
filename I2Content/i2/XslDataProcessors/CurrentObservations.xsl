<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:msxsl="urn:schemas-microsoft-com:xslt"
    xmlns:DataFormat="urn:DataFormat">
    
     <xsl:template match="CurrentObservations">
        <Data type="CurrentObservations">
            <CurrentObservations>
                <xsl:apply-templates/>
            </CurrentObservations>
        </Data>
    </xsl:template>

    <xsl:template match="observation">
        <observation>
            <xsl:apply-templates/>
        </observation>
    </xsl:template>

    <xsl:template match="metadata">
        <metadata>
             <xsl:apply-templates/>
        </metadata>
    </xsl:template>

    <!-- Remove nodes we don't need -->
    <xsl:template match="class">
    </xsl:template>

    <!-- Copy everything else -->
    <xsl:template match="@*|node()">
        <xsl:copy>
            <xsl:apply-templates select="@*|node()"/>
        </xsl:copy>
    </xsl:template>

</xsl:stylesheet>

