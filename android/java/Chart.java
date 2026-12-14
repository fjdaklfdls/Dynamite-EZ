package org.dynamiteez.android;

import java.util.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import org.json.JSONObject;
import android.util.Xml;
import org.xmlpull.v1.XmlPullParser;

final class Chart {
    String id="",name="",music="",cover="",preview="",artist="",noter="",info="Local import";
    int index=-1,level=-1,tier=0;
    boolean plus;
    boolean builtin,ranked,remote;
    ArrayList<String> grades=new ArrayList<>(),maps=new ArrayList<>();
    static final String[] TIERS={"LV","CASUAL","NORMAL","HARD","MEGA","GIGA","TERA"};
    private String searchKey;
    boolean matches(String query){
        if(query.isEmpty())return true;
        if(searchKey==null)searchKey=(name+"\n"+artist+"\n"+noter).toLowerCase(Locale.ROOT);
        return searchKey.contains(query);
    }
    String badge(){return TIERS[tier]+" "+(level<0?"?":Integer.toString(level)+(plus?"+":""));}
    void grade(String type,String text){
        int t=0,l;
        for(int j=1;j<TIERS.length;j++)if(TIERS[j].equalsIgnoreCase(type)){t=j;break;}
        String digits=text.trim();
        boolean extra=digits.endsWith("+");
        if(extra)digits=digits.substring(0,digits.length()-1);
        try{l=Integer.parseInt(digits);}catch(NumberFormatException ex){l=-1;}
        if(l<0||l>=100000)l=-1;
        if(l>level||l==level&&t>tier){level=l;tier=t;plus=extra;}
        // Display numbers are a lossy projection. Preserve non-standard index
        // values (e.g. CUSTOM,15+) across export and subsequent imports.
        grades.add((t==0?type:TIERS[t])+","+text);
    }
    void grades(String s){
        for(String g:s.split(";")){
            if(g.isEmpty())continue;
            String[] v=g.split(",",-1);if(v.length!=2)continue;
            grade(v[0],v[1]);
        }
    }
    Chart(){}
    Chart(String[] r,int idx){
        name=r[0];id=r[1];music=r[2];cover=r[3];artist=r[4];noter=r[5];index=idx;
        builtin=r[6].equals("built");ranked=r[6].equals("ranked");
        if(builtin)cover="BuiltInSets/001/cover.png";
        for(int i=7;i+1<r.length;i+=2)grade(r[i],r[i+1]);
    }
    Chart(JSONObject o,boolean remote){
        this.remote=remote;id=o.optString("B");name=o.optString("N","Untitled");music=o.optString("S");
        cover=o.optString("C");preview=o.optString("P");artist=o.optString("W");noter=o.optString("U");info=o.optString("I","Local import");
        grades(o.optString("H"));
        for(String m:o.optString("M").split(";"))if(!m.isEmpty())maps.add(m);
    }
    String[] files(){
        String[] f=new String[3+maps.size()];f[0]=music;f[1]=cover;f[2]=preview;
        for(int i=0;i<maps.size();i++)f[3+i]=maps.get(i);return f;
    }
    static String clean(String s){
        s=s.replaceAll("[\\p{Cntrl}\\u2028\\u2029]"," ").trim();
        return s.length()>700?s.substring(0,700):s;
    }
    String line(String folder,String uid,String[] paths) throws IOException{
        return line(folder,uid,paths,true);
    }
    String line(String folder,String uid,String[] paths,boolean includeNotes) throws IOException{
        if(maps.size()!=grades.size()||paths.length!=maps.size()+3||maps.isEmpty())throw new IOException("Missing chart or difficulty");
        StringBuilder m=new StringBuilder(),h=new StringBuilder();
        for(int i=0;i<maps.size();i++){
            String value=grades.get(i);
            if(!value.matches("[^,;\\p{Cntrl}]{1,128},[^,;\\p{Cntrl}]{0,128}"))throw new IOException("Invalid difficulty text");
            h.append(value).append(';');m.append(folder).append(paths[i+3]).append(';');
        }
        return "B."+uid+"\nN?"+clean(name)+"\nS?"+folder+paths[0]+"\nC?"+folder+paths[1]+"\nP?"+folder+paths[2]+
            "\nU?"+clean(noter)+"\nW?"+clean(artist)+(includeNotes?"\nI?"+clean(info):"")+"\nH?"+h+"\nM?"+m+"\nE.\n\n";
    }
    static final int MAX_ROWS=10000;
    static List<Chart> parse(byte[] raw)throws Exception{
        List<Chart> rows=new ArrayList<>();JSONObject obj=null;
        BufferedReader in=new BufferedReader(new InputStreamReader(new ByteArrayInputStream(raw),StandardCharsets.UTF_8.newDecoder()));
        String l;while((l=in.readLine())!=null){
            if(l.startsWith("\ufeff"))l=l.substring(1);
            if(l.startsWith("B.")){if(obj!=null)throw new IOException("Incomplete song index");obj=new JSONObject();obj.put("B",l.substring(2));}
            else if(obj!=null&&l.length()>=2&&l.charAt(1)=='?')obj.put(l.substring(0,1),l.substring(2));
            else if(l.equals("E.")&&obj!=null){rows.add(new Chart(obj,false));obj=null;}
            if(rows.size()>MAX_ROWS)throw new IOException("Song limit exceeded");
        }
        if(obj!=null||(rows.size()==0&&raw.length>3))throw new IOException("Unrecognized song index");
        return rows;
    }
    static double validate(byte[] xml)throws Exception{
        if(xml==null||xml.length>18000000)throw new IOException("Missing or oversized XML");
        XmlPullParser p=Xml.newPullParser();p.setFeature(XmlPullParser.FEATURE_PROCESS_DOCDECL,false);
        p.setInput(new ByteArrayInputStream(xml),null);
        double bpm=0,shift=0,min=0,max=0;int lane=0,count=0,depth=0;
        boolean wrapper=false,tempo=false,offset=false;
        HashMap<Integer,Double> tails=new HashMap<>(),holds=new HashMap<>();
        HashSet<Integer> seen=new HashSet<>();
        Map<String,String> note=null;
        for(int type=p.nextToken();type!=XmlPullParser.END_DOCUMENT;type=p.nextToken()){
            if(type==XmlPullParser.DOCDECL||p.getDepth()>48)throw bad();
            String k=p.getName();
            if(type==XmlPullParser.START_TAG){
                int d=p.getDepth();
                if(d==1&&!"CMap".equals(k))throw bad();
                if(d==2){
                    lane=k.equals("m_notes")?1:k.equals("m_notesLeft")?2:k.equals("m_notesRight")?3:0;
                    if(k.equals("m_barPerMin")){if(tempo)throw bad();tempo=true;bpm=num(p.nextText());}
                    else if(k.equals("m_timeOffset")){if(offset)throw bad();offset=true;shift=num(p.nextText());}
                }
                if(d==3)wrapper=lane!=0&&"m_notes".equals(k);
                if("CMapNoteAsset".equals(k)){
                    if(d!=(wrapper?4:3)||lane==0||note!=null||++count>100000)throw bad();
                    note=new HashMap<>();depth=d;
                }else if(note!=null&&d==depth+1&&k.startsWith("m_")){
                    if(note.put(k,p.nextText().trim())!=null)throw bad();
                }
            }else if(type==XmlPullParser.END_TAG&&"CMapNoteAsset".equals(k)){
                if(note==null)throw bad();
                double t=num(note.get("m_time"));max=Math.max(t,max);min=Math.min(t,min);
                num(note.get("m_position"));if(num(note.get("m_width"))<=0)throw bad();
                int id=lane*1000000+id(note.get("m_id"));
                if(!seen.add(id))throw bad();
                String kind=note.get("m_type");
                if("HOLD".equals(kind)){if(holds.put(lane*1000000+id(note.get("m_subId")),t)!=null)throw bad();}
                else if("SUB".equals(kind))tails.put(id,t);
                else if(!"NORMAL".equals(kind)&&!"CHAIN".equals(kind))throw bad();
                note=null;
            }
        }
        if(!(bpm>0&&bpm<100000)||count==0||tails.size()!=holds.size()||(max-min+Math.abs(shift))*60000/bpm>260000000)throw bad();
        for(Integer id:holds.keySet())if(!tails.containsKey(id)||holds.get(id)>tails.get(id))throw bad();
        return (max+Math.abs(shift))*60/bpm+5;
    }
    static IOException bad(){return new IOException("Invalid CMap notes or tempo");}
    static double num(String s)throws IOException{
        try{double n=Double.parseDouble(s);if(Math.abs(n)<1000000)return n;}catch(Exception ignored){}
        throw bad();
    }
    static int id(String s)throws IOException{double n=num(s);if(n>=0&&n==(int)n)return (int)n;throw bad();}
}
