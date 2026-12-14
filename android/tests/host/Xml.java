// Host test double. Excluded from Android builds.
package android.util;
import org.xmlpull.v1.XmlPullParser;
import java.lang.reflect.*;
import javax.xml.stream.*;
import java.io.*;
public final class Xml implements InvocationHandler {
 XMLStreamReader r; int depth=0;
 public static XmlPullParser newPullParser(){return (XmlPullParser)Proxy.newProxyInstance(Xml.class.getClassLoader(),new Class[]{XmlPullParser.class},new Xml());}
 public Object invoke(Object ignored,Method m,Object[] args)throws Exception{
   switch(m.getName()){
    case "setFeature":return null;
    case "setInput":
     XMLInputFactory f=XMLInputFactory.newFactory();f.setProperty(XMLInputFactory.SUPPORT_DTD,false);f.setProperty(XMLInputFactory.IS_SUPPORTING_EXTERNAL_ENTITIES,false);r=f.createXMLStreamReader((InputStream)args[0]);return null;
    case "nextToken":
     if(r.isEndElement())depth--;
     switch(r.next()){
       case XMLStreamReader.START_ELEMENT:depth++;return XmlPullParser.START_TAG;
       case XMLStreamReader.END_ELEMENT:return XmlPullParser.END_TAG;
       case XMLStreamReader.END_DOCUMENT:return XmlPullParser.END_DOCUMENT;
       case XMLStreamReader.DTD:return XmlPullParser.DOCDECL;
       default:return XmlPullParser.TEXT;
     }
    case "getName":return r.hasName()?r.getLocalName():null;
    case "nextText":return r.getElementText();
    case "getDepth":return depth;
    default:throw new UnsupportedOperationException(m.getName());
   }
 }
}
