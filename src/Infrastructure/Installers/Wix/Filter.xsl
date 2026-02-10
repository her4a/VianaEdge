<?xml version="1.0" encoding="utf-8"?>
<xsl:stylesheet version="1.0" 
    xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
    xmlns:wix="http://schemas.microsoft.com/wix/2006/wi">

  <xsl:output method="xml" indent="yes" omit-xml-declaration="yes" />

  <xsl:template match="@*|node()">
    <xsl:copy>
      <xsl:apply-templates select="@*|node()" />
    </xsl:copy>
  </xsl:template>

  <xsl:key name="GuardExeToRemove" match="wix:Component[wix:File/@Source='$(var.SourceDir)\VianaGuard.exe']" use="@Id" />
  
  <xsl:template match="wix:Component[key('GuardExeToRemove', @Id)]" />
  <xsl:template match="wix:ComponentRef[key('GuardExeToRemove', @Id)]" />

</xsl:stylesheet>