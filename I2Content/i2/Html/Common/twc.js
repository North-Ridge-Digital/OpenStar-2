
// alert( 'TWC loaded' );

if (typeof TWC === "undefined" || !TWC) {
    var TWC = {};
}

TWC.xmlHttpGet = function (strURL, onLoaded)
{
    var xmlHttpReq = false;
    
    // Mozilla/Safari/IE7
    if( window.XMLHttpRequest )
    {
    	xmlHttpReq = new XMLHttpRequest();
    }
    else
    {
		  try{ if (!xmlHttpReq) xmlHttpReq = new ActiveXObject("Msxml2.XMLHTTP.6.0") }catch(e){}
		  try{ if (!xmlHttpReq) xmlHttpReq = new ActiveXObject("Msxml2.XMLHTTP.3.0") }catch(e){}
		  try{ if (!xmlHttpReq) xmlHttpReq = new ActiveXObject("Msxml2.XMLHTTP") }catch(e){}
		  try{ if (!xmlHttpReq) xmlHttpReq = new ActiveXObject("Microsoft.XMLHTTP") }catch(e){}
    }

    if (xmlHttpReq.overrideMimeType)
    {
			xmlHttpReq.overrideMimeType('text/xml');
    }

    xmlHttpReq.open('GET', strURL, true);
    xmlHttpReq.onreadystatechange = function() 
    {
        if (xmlHttpReq.readyState == 4) 
        {
					var result = { 
						xml: function () { 
							return xmlHttpReq.responseXML;
						},
						text: function () {
							return xmlHttpReq.responseText;
						},
						status: xmlHttpReq.status
					};
			
					onLoaded(result);
        }
    }
    
    xmlHttpReq.send(null);
    
    return { 
			url: strURL,
			abort: function () {
				xmlHttpReq.abort();
			}
		};
};

TWC.xml2json = function (xml) 
{
   var X = {
      toObj: function(xml) {
         var o = {};
         if ( xml === null ) return o;
         if (xml.nodeType==1) {   // element node ..
            if (xml.attributes.length)   // element with attributes  ..
               for (var i=0; i<xml.attributes.length; i++)
                  o[xml.attributes[i].nodeName] = xml.attributes[i].nodeValue;
            if (xml.firstChild) { // element has child nodes ..
               var textChild=0, cdataChild=0, hasElementChild=false;
               for (var n=xml.firstChild; n; n=n.nextSibling) {
                  if (n.nodeType==1) hasElementChild = true;
                  else if (n.nodeType==3 && n.nodeValue.match(/[^ \f\n\r\t\v]/)) textChild++; // non-whitespace text
                  else if (n.nodeType==4) cdataChild++; // cdata section node
               }
               if (hasElementChild) {
                  if (textChild < 2 && cdataChild < 2) { // structured element with evtl. a single text or/and cdata node ..
                     X.removeWhite(xml);
                     for (var n=xml.firstChild; n; n=n.nextSibling) {
                        if (n.nodeType == 3)  // text node
                           o["_text"] = n.nodeValue;
                        else if (n.nodeType == 4)  // cdata node
                           o["_cdata"] = n.nodeValue;
                        else if (o[n.nodeName]) {  // multiple occurence of element ..
                              o[n.nodeName][o[n.nodeName].length] = X.toObj(n);
                        }
                        else  // first occurence of element..
                           o[n.nodeName] = new Array(X.toObj(n));
                     }
                  }
                  else { // mixed content
                     if (!xml.attributes.length)
                        o = X.innerXml(xml);
                     else
                        o["_text"] = X.innerXml(xml);
                  }
               }
               else if (textChild) { // pure text
                  if (!xml.attributes.length)
                     o = X.innerXml(xml);
                  else
                     o["_text"] = X.innerXml(xml);
               }
               else if (cdataChild) { // cdata
                  if (cdataChild > 1)
                     o = X.innerXml(xml);
                  else
                     for (var n=xml.firstChild; n; n=n.nextSibling)
                        o["_cdata"] = n.nodeValue;
               }
            }
            if (!xml.attributes.length && !xml.firstChild) o = null;
         }
         else if (xml.nodeType==9) { // document.node
            o = X.toObj(xml.documentElement);
         }
         else
            alert("unhandled node type: " + xml.nodeType);
         return o;
      },
      innerXml: function(node) {
         var s = ""
         if ("innerHTML" in node)
            s = node.innerHTML;
         else {
            var asXml = function(n) {
               var s = "";
               if (n.nodeType == 1) {
                  s += "<" + n.nodeName;
                  for (var i=0; i<n.attributes.length;i++)
                     s += " " + n.attributes[i].nodeName + "=\"" + (n.attributes[i].nodeValue||"").toString() + "\"";
                  if (n.firstChild) {
                     s += ">";
                     for (var c=n.firstChild; c; c=c.nextSibling)
                        s += asXml(c);
                     s += "</"+n.nodeName+">";
                  }
                  else
                     s += "/>";
               }
               else if (n.nodeType == 3)
                  s += n.nodeValue;
               else if (n.nodeType == 4)
                  s += "<![CDATA[" + n.nodeValue + "]]>";
               return s;
            };
            for (var c=node.firstChild; c; c=c.nextSibling)
               s += asXml(c);
         }
         return s;
      },
      removeWhite: function(e) {
      	 if ( e === null ) return e;
         e.normalize();
         for (var n = e.firstChild; n; ) {
            if (n.nodeType == 3) {  // text node
               if (!n.nodeValue.match(/[^ \f\n\r\t\v]/)) { // pure whitespace text node
                  var nxt = n.nextSibling;
                  e.removeChild(n);
                  n = nxt;
               }
               else
                  n = n.nextSibling;
            }
            else if (n.nodeType == 1) {  // element node
               X.removeWhite(n);
               n = n.nextSibling;
            }
            else                      // any other node
               n = n.nextSibling;
         }
         return e;
      }
   };

   if (xml === null ) return null;

   if (xml.nodeType == 9) // document node
      xml = xml.documentElement;

   if (xml === null ) return null;

   return X.toObj(X.removeWhite(xml));
};

/*
<!--[if lt IE 7]>
TWC.fixPNGs = function () // correctly handle PNG transparency in Win IE 5.5 & 6.
{
   var arVersion = navigator.appVersion.split("MSIE")
   var version = parseFloat(arVersion[1])
   if ((version >= 5.5) && (document.body.filters)) 
   {
      for(var i=0; i<document.images.length; i++)
      {
         var img = document.images[i]
         var imgName = img.src.toUpperCase()
         if (imgName.substring(imgName.length-3, imgName.length) == "PNG")
         {
            var imgID = (img.id) ? "id='" + img.id + "' " : ""
            var imgClass = (img.className) ? "class='" + img.className + "' " : ""
            var imgTitle = (img.title) ? "title='" + img.title + "' " : "title='" + img.alt + "' "
            var imgStyle = "display:inline-block;" + img.style.cssText 
            if (img.align == "left") imgStyle = "float:left;" + imgStyle
            if (img.align == "right") imgStyle = "float:right;" + imgStyle
            if (img.parentElement.href) imgStyle = "cursor:hand;" + imgStyle
            var strNewHTML = "<span " + imgID + imgClass + imgTitle
            + " style=\"" + "width:" + img.width + "px; height:" + img.height + "px;" + imgStyle + ";"
            + "filter:progid:DXImageTransform.Microsoft.AlphaImageLoader"
            + "(src=\'" + img.src + "\', sizingMethod='scale');\"></span>" 
            img.outerHTML = strNewHTML
            i = i-1
         }
      }
   }
};

window.attachEvent("onload", TWC.fixPNGs);
<![endif]-->*/
