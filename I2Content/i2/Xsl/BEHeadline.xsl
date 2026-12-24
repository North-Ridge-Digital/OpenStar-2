<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
    xmlns:user="urn:my-scripts">
<xsl:include href="BECommon.xsl" />

<xsl:param name="bLocCd" />
<xsl:param name="eOfficeId" />
<xsl:param name="ePhenom" />
<xsl:param name="eSgnfcnc" />
<xsl:param name="eETN" />
<xsl:param name="eventIndex" />
<xsl:param name="bLang" />
<xsl:param name="type" />

<xsl:variable name="headline" select="/BERecord/BEData/bHdln[position() = $eventIndex] | /DerivedBERecord/BEData/bHdln[position() = $eventIndex]" />

<xsl:template match="BERecord|DerivedBERecord">
	<DerivedBEHeadline derivedKey="{$bLocCd}_{$eOfficeId}_{$ePhenom}_{$eSgnfcnc}_{$eETN}_{$bLang}" beRecordKey="{BEHdr/bSgmntChksum}" type="{$type}" >
		<xsl:apply-templates />
	</DerivedBEHeadline>
</xsl:template>

<xsl:template match="BEHdr/bEvent">
    <xsl:if test="(eOfficeId = $eOfficeId) and (ePhenom = $ePhenom) and (eSgnfcnc = $eSgnfcnc) and (eETN = $eETN)">
        <bEvent>
            <xsl:apply-templates />
            <xsl:copy-of select="$headline" />
        </bEvent>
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

<xsl:template match="BEData/bHdln">
</xsl:template>

<!-- Copy everything else -->
<xsl:template match="@*|node()">
  <xsl:copy>
    <xsl:apply-templates select="@*|node()" />
  </xsl:copy>
</xsl:template>

</xsl:stylesheet>