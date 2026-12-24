<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:DataFormat="urn:DataFormat">

<xsl:template match="IDRecord">
<Data>
	<xsl:if test="IDHdr/idxTyp = 1">
		<DerivedAchesAndPainRecord>
			<xsl:apply-templates/>
		</DerivedAchesAndPainRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 2">
		<DerivedBreathingRecord>
			<xsl:apply-templates/>
		</DerivedBreathingRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 3">
		<DerivedWateringRecord>
			<xsl:apply-templates/>
		</DerivedWateringRecord>
	</xsl:if>	
	<xsl:if test="IDHdr/idxTyp = 4">
		<DerivedTravelRecord>
			<xsl:apply-templates/>
		</DerivedTravelRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 5">
		<DerivedStaticRecord>
			<xsl:apply-templates/>
		</DerivedStaticRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 6">
		<DerivedSkiRecord>
			<xsl:apply-templates/>
		</DerivedSkiRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 7">
		<DerivedHeatingAndCoolingRecord>
			<xsl:apply-templates/>
		</DerivedHeatingAndCoolingRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 8">
		<DerivedFrostPotentialRecord>
			<xsl:apply-templates/>
		</DerivedFrostPotentialRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 9">
		<DerivedSightSeeingRecord>
			<xsl:apply-templates/>
		</DerivedSightSeeingRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 10">
		<DerivedDrySkinRecord>
			<xsl:apply-templates/>
		</DerivedDrySkinRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 11">
		<DerivedTreePollenRecord>
			<xsl:apply-templates/>
		</DerivedTreePollenRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 12">
		<DerivedGrassPollenRecord>
			<xsl:apply-templates/>
		</DerivedGrassPollenRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 13">
		<DerivedRagweedPollenRecord>
			<xsl:apply-templates/>
		</DerivedRagweedPollenRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 14">
		<DerivedMosquitoRecord>
			<xsl:apply-templates/>
		</DerivedMosquitoRecord>
	</xsl:if>
	<xsl:if test="IDHdr/idxTyp = 15">
		<DerivedEveningMosquitoRecord>
			<xsl:apply-templates/>
		</DerivedEveningMosquitoRecord>
	</xsl:if>
</Data>
</xsl:template>

<!-- Copy everything else -->
<xsl:template match="@*|node()">
  <xsl:copy>
    <xsl:apply-templates select="@*|node()"/>
  </xsl:copy>
</xsl:template>

</xsl:stylesheet>
