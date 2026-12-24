<?xml version="1.0" encoding="ISO-8859-1"?>
<xsl:stylesheet version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
	xmlns:DataFormat="urn:DataFormat">

<xsl:template match="DFRecord">
<Data>
	<DerivedDFRecord>
		<xsl:apply-templates/>
	</DerivedDFRecord>
</Data>
</xsl:template>

<xsl:template match="DFData">
	<!-- daytime data -->
	<DFData>
		<dow><xsl:value-of select="dow" /></dow>
		<fcstValDay><xsl:value-of select="fcstValDay" /></fcstValDay>
		<locValDay><xsl:value-of select="locValDay" /></locValDay>
		<locValTm24><xsl:value-of select="locValTm" /></locValTm24>
		<locValTm>070000</locValTm>
		<dyNght>D</dyNght>
		
		<hiTmpF><xsl:value-of select="hiTmpF" /></hiTmpF>
		<loTmpF />
		<hiTmpC><xsl:value-of select="hiTmpC" /></hiTmpC>
		<loTmpC />
		<sky><xsl:value-of select="sky12" /></sky>
		<skyX><xsl:value-of select="sky12X" /></skyX>
		<skyX24><xsl:value-of select="skyX" /></skyX24>
		<shrtCst><xsl:value-of select="shrtCst" /></shrtCst>
		<snsblWx><xsl:value-of select="snsblWx12" /></snsblWx>
		<snsblWx24><xsl:value-of select="snsblWx" /></snsblWx24>
		<wxPhrasePart1><xsl:value-of select="subPhrs12Prt1" /></wxPhrasePart1>
		<wxPhrasePart2><xsl:value-of select="subPhrs12Prt2" /></wxPhrasePart2>
		<wxPhrasePart3><xsl:value-of select="subPhrs12Prt3" /></wxPhrasePart3>
		<wxPhrase24Part1><xsl:value-of select="subPhrs24Prt1" /></wxPhrase24Part1>
		<wxPhrase24Part2><xsl:value-of select="subPhrs24Prt2" /></wxPhrase24Part2>
		<wxPhrase24Part3><xsl:value-of select="subPhrs24Prt3" /></wxPhrase24Part3>
		<tSnsblWx><xsl:value-of select="tSnsblWx12" /></tSnsblWx>
		<tSnsblWx24><xsl:value-of select="tSnsblWx" /></tSnsblWx24>
		<wrlsWx><xsl:value-of select="wrlsWx12" /></wrlsWx>
		<pOP><xsl:value-of select="pOP12" /></pOP>
		<pOP24><xsl:value-of select="pOP24" /></pOP24>
		<precipTyp><xsl:value-of select="precipTyp12" /></precipTyp>
		<precipTyp24><xsl:value-of select="precipTyp24" /></precipTyp24>
		<cPOS><xsl:value-of select="cPOS12" /></cPOS>

		<wSpdM><xsl:value-of select="wSpdM12" /></wSpdM>
		<wSpdK><xsl:value-of select="wSpdK12" /></wSpdK>
		<wSpdKn><xsl:value-of select="wSpdKn12" /></wSpdKn>
		<wDir><xsl:value-of select="wDir12" /></wDir>
		<wDirAsc><xsl:value-of select="wDirAsc12" /></wDirAsc>
		<clds><xsl:value-of select="clds12" /></clds>
		<qpf><xsl:value-of select="qpf12" /></qpf>
		<qpf24><xsl:value-of select="qpf" /></qpf24>
		<snwQpf><xsl:value-of select="snwQpf12" /></snwQpf>
		<snwAccum><xsl:value-of select="snwAccum12" /></snwAccum>
		<snwAccum24><xsl:value-of select="snwAccum" /></snwAccum24>
		<extQulfr><xsl:value-of select="extQulfr12" /></extQulfr>
		<extQulfr24><xsl:value-of select="extQulfr" /></extQulfr24>
		
		<rH><xsl:value-of select="rH12" /></rH>
		<wCF><xsl:value-of select="wCF12" /></wCF>
		<wCC><xsl:value-of select="wCC12" /></wCC>
		
		<hIF><xsl:value-of select="hIF" /></hIF>
		<hIC><xsl:value-of select="hIC" /></hIC>

		<uvIdx><xsl:value-of select="uvIdx" /></uvIdx>
		<uvIdxRw><xsl:value-of select="uvIdxRw" /></uvIdxRw>
		<uvDes><xsl:value-of select="uvDes" /></uvDes>
		<uvWrn><xsl:value-of select="uvWrn" /></uvWrn>
		<glfCat><xsl:value-of select="glfCat" /></glfCat>
		<glfIdx><xsl:value-of select="glfIdx" /></glfIdx>
		
		<sunrise><xsl:value-of select="sunrise" /></sunrise>
		<sunset><xsl:value-of select="sunset" /></sunset>
		<mnRise><xsl:value-of select="mnRise" /></mnRise>
		<mnSet><xsl:value-of select="mnSet" /></mnSet>
		<wxMan><xsl:value-of select="wxMan12" /></wxMan>
		<wxMan24><xsl:value-of select="wxMan24" /></wxMan24>
	</DFData>

	<!-- nighttime data -->
	<DFData>
		<dow><xsl:value-of select="dow" /></dow>
		<fcstValDay><xsl:value-of select="fcstValDay" /></fcstValDay>
		<locValDay><xsl:value-of select="locValDay" /></locValDay>
		<locValTm24><xsl:value-of select="locValTm" /></locValTm24>
		<locValTm>190000</locValTm>
		<dyNght>N</dyNght>
		
		<hiTmpF />
		<loTmpF><xsl:value-of select="loTmpF" /></loTmpF>
		<hiTmpC />
		<loTmpC><xsl:value-of select="loTmpC" /></loTmpC>
		<sky><xsl:value-of select="sky12_24" /></sky>
		<skyX><xsl:value-of select="sky12_24X" /></skyX>
		<skyX24 />
		<shrtCst />
		<snsblWx><xsl:value-of select="snsblWx12_24" /></snsblWx>
		<snsblWx24 />
		<wxPhrasePart1><xsl:value-of select="subPhrs12_24Prt1" /></wxPhrasePart1>
		<wxPhrasePart2><xsl:value-of select="subPhrs12_24Prt2" /></wxPhrasePart2>
		<wxPhrasePart3><xsl:value-of select="subPhrs12_24Prt3" /></wxPhrasePart3>
		<wxPhrase24Part1 />
		<wxPhrase24Part2 />
		<wxPhrase24Part3 />
		<tSnsblWx><xsl:value-of select="tSnsblWx12_24" /></tSnsblWx>
		<tSnsblWx24 />
		<wrlsWx><xsl:value-of select="wrlsWx12_24" /></wrlsWx>
		<pOP><xsl:value-of select="pOP12_24" /></pOP>
		<pOP24 />
		<precipTyp><xsl:value-of select="precipTyp12_24" /></precipTyp>
		<precipTyp24 />
		<cPOS><xsl:value-of select="cPOS12_24" /></cPOS>

		<wSpdM><xsl:value-of select="wSpdM12_24" /></wSpdM>
		<wSpdK><xsl:value-of select="wSpdK12_24" /></wSpdK>
		<wSpdKn><xsl:value-of select="wSpdKn12_24" /></wSpdKn>
		<wDir><xsl:value-of select="wDir12_24" /></wDir>
		<wDirAsc><xsl:value-of select="wDirAsc12_24" /></wDirAsc>
		<clds><xsl:value-of select="clds12_24" /></clds>
		<qpf><xsl:value-of select="qpf12_24" /></qpf>
		<qpf24 />
		<snwQpf><xsl:value-of select="snwQpf12_24" /></snwQpf>
		<snwAccum><xsl:value-of select="snwAccum12_24" /></snwAccum>
		<snwAccum24 />
		<extQulfr><xsl:value-of select="extQulfr12_24" /></extQulfr>
		<extQulfr24 />
		
		<rH><xsl:value-of select="rH12_24" /></rH>
		<wCF><xsl:value-of select="wCF12_24" /></wCF>
		<wCC><xsl:value-of select="wCC12_24" /></wCC>

		<hIF />
		<hIC />
		
		<uvIdx />
		<uvIdxRw />
		<uvDes />
		<uvWrn />
		<glfCat />
		<glfIdx />

		<sunrise />
		<sunset><xsl:value-of select="sunset" /></sunset>
		<mnRise><xsl:value-of select="mnRise" /></mnRise>
		<mnSet><xsl:value-of select="mnSet" /></mnSet>
		<wxMan><xsl:value-of select="wxMan12_24" /></wxMan>
		<wxMan24 />
	</DFData>
</xsl:template>

<!-- Copy everything else -->
<xsl:template match="@*|node()">
  <xsl:copy>
    <xsl:apply-templates select="@*|node()"/>
  </xsl:copy>
</xsl:template>

</xsl:stylesheet>
