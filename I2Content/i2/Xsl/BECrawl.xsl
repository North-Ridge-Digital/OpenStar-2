<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0" 
    xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
    xmlns:user="urn:my-scripts">
<xsl:include href="BECommon.xsl" />

<xsl:param name="bLocCd" />
<xsl:param name="eOfficeId" />
<xsl:param name="ePhenom" />
<xsl:param name="eSgnfcnc" />
<xsl:param name="eETN" />
<xsl:param name="bLang"/>

<xsl:template match="BERecord|DerivedBERecord">
	<xsl:variable name="beRecordKey"><xsl:value-of select="BEHdr/bEvent/eOfficeId"/></xsl:variable>
		<DerivedBECrawl derivedKey="{$bLocCd}_{$eOfficeId}_{$ePhenom}_{$eSgnfcnc}_{$eETN}_{$bLang}" beRecordKey="{BEHdr/bSgmntChksum}">
			<xsl:apply-templates />
		</DerivedBECrawl>
</xsl:template>

<!-- Select only one event-->
<xsl:template match="BEHdr/bEvent">
    <xsl:if test="(eOfficeId = $eOfficeId) and (ePhenom = $ePhenom) and (eSgnfcnc = $eSgnfcnc) and (eETN = $eETN)">
        <bEvent>
            <xsl:apply-templates />
        </bEvent>
    </xsl:if>
</xsl:template>

<!-- In BEData node if there is no bLang node add it as English-->
<xsl:template match="BEData">
	<BEData>
		<xsl:if test="(not(bLang)) and (bNarrTxt/@bNarrTxtLang = 'en-US')">
			<bLang>ENG</bLang>
		</xsl:if>
		<xsl:apply-templates />
	</BEData>
</xsl:template>

<!-- Use only bNarrTxt if bNarrTxtLang is US or doesn't have bNarrTxtLang attribute-->
<xsl:template match="BEData/bNarrTxt">
	<xsl:if test="(@bNarrTxtLang = 'en-US') or ((not(@bNarrTxtLang)) and (../bLang = 'ENG'))">
		<bNarrTxt bNarrTxtLang = 'en-US'>
			<xsl:apply-templates />
		</bNarrTxt>
	</xsl:if>
</xsl:template>

<!-- CAN, UPG, and REM types may come already expired. For those types we need to change Expiration date to be able to store them for processing-->
<xsl:template match="eExpTmUTC">
    <xsl:choose>
        <xsl:when test="(../eActionCd = 'CAN') or (../eActionCd = 'UPG') or (../eActionCd = 'REM')">
            <eExpTmUTC><xsl:value-of select="user:getExpirationTime()"/></eExpTmUTC>
        </xsl:when>
        <xsl:otherwise>
            <eExpTmUTC><xsl:value-of select="."/></eExpTmUTC>
        </xsl:otherwise>
    </xsl:choose>
</xsl:template>

<!-- Copy everything else -->
<xsl:template match="@*|node()">
  <xsl:copy>
    <xsl:apply-templates select="@*|node()" />
  </xsl:copy>
</xsl:template>

</xsl:stylesheet>