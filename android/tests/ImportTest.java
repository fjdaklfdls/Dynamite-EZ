package org.dynamiteez.android;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.JSONArray;
import static org.dynamiteez.android.Shelf.*;

// Exercise the packaged importer with only synthetic content. The small host
// adapters replace Android graphics, XML tokenization and the Unity codec.
public final class ImportTest {
    final File temp;
    final byte[] catalog;
    final byte[] audio=silence(7),picture=Base64.getDecoder().decode(
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII=");
    ImportTest(File folder,byte[] cat)throws Exception{temp=folder;catalog=cat;}
    static void expect(boolean ok,String msg){if(!ok)throw new AssertionError(msg);}
    static byte[] utf(String s){return s.getBytes(StandardCharsets.UTF_8);}
    static String xml(int time){
        return "<CMap><m_barPerMin>50</m_barPerMin><m_notes><m_notes><CMapNoteAsset><m_id>1</m_id><m_time>"+time+
            "</m_time><m_position>2</m_position><m_width>1</m_width><m_type>NORMAL</m_type></CMapNoteAsset></m_notes></m_notes></CMap>";
    }
    static String row(int n,String k){
        return "B."+String.format(Locale.ROOT,"%024x",n)+"\nN?"+k+"\nS?"+k+".mp3\nC?"+k+".png\nP?"+k+".mp3\nH?HARD,10;\nM?"+k+".xml;\nE.\n";
    }
    static byte[] zip(Object... pairs)throws Exception{
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        try(ZipOutputStream z=new ZipOutputStream(bytes)){
            for(int i=0;i<pairs.length;i+=2){
                z.putNextEntry(new ZipEntry((String)pairs[i]));
                Object b=pairs[i+1];z.write(b instanceof String?utf((String)b):(byte[])b);z.closeEntry();
            }
        }
        return bytes.toByteArray();
    }
    Shelf shelf()throws Exception{
        File library=Files.createTempDirectory(temp.toPath(),"songs-").toFile();
        Shelf s=new Shelf(library,temp);s.catalog(catalog);return s;
    }
    static Result install(Shelf s,byte[] zip)throws Exception{
        File f=new File(s.cache,"pack.zip");put(f,zip);
        try(Shelf.Batch tx=s.new Batch()){
            Packs p=new Packs(s,false,x->{});p.batch=tx;p.archive(f,0);return tx.commit();
        }
    }
    static Result scan(Shelf s)throws Exception{return new Packs(s,false,x->{}).run(null);}
    static void rejected(Shelf s,byte[] data)throws Exception{
        byte[] prior=Files.readAllBytes(s.index.toPath());
        try{install(s,data);throw new AssertionError("Damaged or oversized ZIP accepted");}
        catch(IOException expected){expect(Arrays.equals(prior,Files.readAllBytes(s.index.toPath())),"Index changed");}
    }
    void matching()throws Exception{
        Shelf s=shelf();
        expect(s.remote.stream().anyMatch(c->c.badge().equals("GIGA 2041")),"Four-digit catalog level");
        Chart plus=new Chart();plus.grades("HARD,15+;");
        expect(plus.badge().equals("HARD 15+"),"Plus level");
        byte[] pair=zip("A.mp3",audio,"A.png",picture,"A_G15.xml",xml(1),"B.png",picture,"B_H10.xml",xml(2));
        Result r=install(s,pair);
        expect(r.added==1&&r.broken==1&&s.installed().get(0).maps.size()==1,"Merged unrelated maps");
        byte[] before=Files.readAllBytes(s.index.toPath());
        expect(install(s,pair).skipped==1&&Arrays.equals(before,Files.readAllBytes(s.index.toPath())),"Repeat ZIP");
        r=install(s,zip("a.mp3.rnx",audio,"a.png.rnx",picture,"a_G15.xml.rnx",xml(3),
            "b.mp3.rnx",audio,"b.png.rnx",picture,"b_H10.xml.rnx",xml(4)));
        expect(r.added==2&&r.broken==0,"Wrapped pairs");
        String explicit="{\"musicFile\":\"Audio/x.mp3\",\"cover\":\"Assets/bg.png\",\"charts\":["+
            "{\"difficulty\":\"TERA\",\"level\":18,\"file\":\"Maps/high.xml\"},"+
            "{\"difficulty\":\"NORMAL\",\"rating\":5,\"path\":\"Maps/low.xml\"}]}";
        s=shelf();r=install(s,zip("info.json","\ufeff"+explicit,"Audio/x.mp3",audio,"Assets/bg.png",picture,
            "Maps/high.xml",xml(9),"Maps/low.xml",xml(1),"Maps/draft.xml",xml(2)));
        Chart c=s.installed().get(0);
        expect(r.added==1&&r.broken==1&&c.grades.equals(Arrays.asList("TERA,18","NORMAL,5")),"Explicit order and draft");
        expect(Arrays.equals(bytes(s.local(c.maps.get(0)),10000),utf(xml(9))),"Wrong first map");
        String dict="{\"musicFile\":\"music.mp3\",\"difficulties\":{\"TERA\":{\"map\":\"hi.xml\",\"level\":17},\"NORMAL\":{\"file\":\"lo.xml\",\"level\":5}}}";
        s=shelf();r=install(s,zip("info.json",dict,"music.mp3",audio,"cover.png",picture,"hi.xml",xml(9),"lo.xml",xml(1)));
        expect(r.added==1&&s.installed().get(0).grades.equals(Arrays.asList("NORMAL,5","TERA,17")),"Object mappings");
        s=shelf();r=install(s,zip("info.json",dict,"unrelated.mp3",audio,"cover.png",picture,"hi.xml",xml(9),"lo.xml",xml(1)));
        expect(r.added==0&&r.broken==1,"Ignored missing explicit song");
        r=install(s,zip("song/Audio/song.mp3",audio,"song/Assets/cover.png",picture,"song/Maps/G15.xml",xml(4)));
        expect(r.added==1&&s.installed().get(0).grades.get(0).equals("GIGA,15"),"Inferred separate folders");
        String partial=row(9,"song").replace("HARD,10;","HARD,10;TERA,18;").replace("song.xml;","song.xml;absent.xml;");
        r=install(s,zip(INDEX,partial,"song.xml",xml(5),"song.mp3",audio,"song.png",picture));
        expect(r.added==0&&r.broken==1,"Incomplete index rediscovered");
        StringBuilder rows=new StringBuilder();
        for(int i=0;i<100;i++)rows.append(row(i,"absent"+i));
        rows.append(row(100,"test"));
        r=install(s,zip(INDEX,rows.toString(),"test.xml",xml(5),"test.mp3",audio,"test.png",picture));
        expect(r.added==1,"Absent indexed rows used import budget");
        System.out.println("PASS loose and wrapped pairs, manifests, explicit order, split folders, incomplete and partial indexes");
    }
    void failures()throws Exception{
        Shelf s=shelf();
        byte[] good=zip("A.mp3",audio,"A.png",picture,"A_G15.xml",xml(1));
        expect(install(s,zip("a.zip",zip("b.zip",zip("c.zip",good)))).added==1,"Nested ZIP");
        rejected(s,zip("bad/../a.xml",xml(1)));
        rejected(s,zip("x.zip",zip("a.zip",zip("b.zip",zip("c.zip",good)))));
        rejected(s,zip("A.xml",xml(1),"a.xml",xml(1)));
        Object[] many=new Object[202];
        for(int i=0;i<101;i++){many[i*2]=i+".xml";many[i*2+1]=xml(i);}
        rejected(s,zip(many));
        byte[] valid=zip("B.mp3",audio,"B.png",picture,"B_H10.xml",xml(2));
        byte[] damaged=zip("good.zip",valid,"bad.zip","no");
        rejected(s,damaged);
        put(s.local("broken.zip"),damaged);
        Result result=scan(s);
        expect(result.added==0&&result.broken==1&&s.installed().size()==1,"Partial nested commit");
        expect(install(s,valid).added==1,"Recovery after failure");
        byte[] bad=new byte[96];bad[0]=(byte)0xff;bad[1]=(byte)0xeb;bad[2]=(byte)0x90;
        expect(!audioOK(bad)&&audioOK(audio)&&!audioOK(Arrays.copyOf(audio,96)),"Frame validation");
        for(String map:Arrays.asList(xml(1).replace("<m_notes><m_notes>","<m_notes><wrong>").replace("</m_notes></m_notes>","</wrong></m_notes>"),
                xml(1).replace("<m_width>1","<m_width>0"),xml(1).replace("<m_time>1","<m_time>NaN"))){
            try{Chart.validate(utf(map));throw new AssertionError("Malformed chart accepted");}catch(IOException ok){}
        }
        System.out.println("PASS archive limits and rollback, traversal, name collisions, malformed audio and CMap");
    }
    void scanAndSave()throws Exception{
        Shelf s=shelf();
        for(int i=0;i<=100;i++){
            if(i==100)expect(scan(s).added==100,"First 100 songs");
            Files.write(s.local("s"+i+".mp3").toPath(),audio);
            Files.write(s.local("s"+i+".png").toPath(),picture);
            Files.write(s.local("s"+i+"_M12.xml").toPath(),utf(xml(i)));
        }
        Result again=scan(s);
        expect(again.added==1&&again.skipped==100,"Repeated scan stalled");
        s=shelf();
        String pristine="\ufeff"+row(1,"a").replace("H?","X?kept\nH?").replace("\n","\r\n");
        byte[] data=utf(xml(6));put(s.local("a.xml"),data);
        put(s.index,utf(pristine.replace("HARD,10;","NORMAL,-1;")));
        s.levels.put(sha(data),"");
        expect(scan(s).repaired==0,"Repaired an ambiguous level");
        s.levels.put(sha(data),"HARD,10");
        expect(scan(s).repaired==1&&Arrays.equals(bytes(s.index,2048),utf(pristine)),"Lossy level repair");
        s=shelf();
        StringBuilder rows=new StringBuilder();
        for(int i=0;i<10000;i++)rows.append(row(i%9999,"absent"+i));
        byte[] full=utf(rows.toString());put(s.index,full);
        Result result=install(s,zip("A.mp3",audio,"A.png",picture,"A_G15.xml",xml(1)));
        expect(result.added==0&&result.broken==1&&s.installed().size()==10000&&Arrays.equals(bytes(s.index,16000000),full),"10,001st row committed");
        s=shelf();
        try(Shelf.Batch tx=s.new Batch()){
            byte[] changed=utf(row(4,"changed"));put(s.index,changed);
            tx.add.append(row(9,"bogus"));tx.updated=utf(row(1,"dummy"));
            try{tx.commit();throw new AssertionError("Invalid candidate committed");}catch(IOException ok){}
            expect(Arrays.equals(bytes(s.index,4096),changed),"Changed index overwritten");
        }
        s=shelf();
        File abandoned=new File(s.root,".ez-import-"+UUID.randomUUID());
        File foreign=new File(s.root,".ez-import-"+UUID.randomUUID());
        expect(abandoned.mkdir()&&new File(abandoned,MARKER).createNewFile()&&foreign.mkdir(),"Staging setup");
        try(Shelf.Batch tx=s.new Batch()){
            s.cleanup();
            expect(!abandoned.exists()&&foreign.exists()&&tx.stage.exists(),"Unsafe staging cleanup");
            Packs p=new Packs(s,false,x->{});p.batch=tx;
            File zip=new File(s.cache,"change.zip");put(zip,goodSong());p.archive(zip,0);
            byte[] external=utf(row(12,"external"));put(s.index,external);
            try{tx.commit();throw new AssertionError("Concurrent write accepted");}catch(IOException ok){}
            expect(Arrays.equals(bytes(s.index,4096),external),"External index overwritten");
            for(File f:s.root.listFiles())expect(!f.getName().startsWith("EZ-"),"Orphan after rollback");
        }
        System.out.println("PASS repeat scan, BOM and CRLF repair, uncertain grade, real row limit and candidate validation");
    }
    byte[] goodSong()throws Exception{
        return zip("A.mp3",audio,"A.png",picture,"A_G15.xml",xml(1));
    }
    void identity()throws Exception{
        Shelf s=shelf();Chart official=s.remote.get(0);
        byte[][] data={audio,picture,silence(6),utf(xml(3))};
        String[] files=official.files();
        for(int i=0;i<files.length;i++)s.files.put(files[i],new JSONArray().put(data[i].length).put(sha(data[i])));
        byte[] pack=zip(files[0],data[0],files[1],data[1],files[2],data[2],files[3],data[3]);
        expect(install(s,pack).added==1,"First loose import");
        String local=s.installed().get(0).id;
        expect(local.equals(s.owners(s.installed()).get(official.id)),"Loose Store badge");
        try(Shelf.Batch tx=s.new Batch()){
            tx.item(official,k->{throw new AssertionError("Re-downloaded");},false);
            expect(tx.commit().skipped==1,"Store duplicate");
        }
        Shelf other=shelf();
        for(int i=0;i<files.length;i++)other.files.put(files[i],s.files.getJSONArray(files[i]));
        try(Shelf.Batch tx=other.new Batch()){
            tx.item(official,k->data[Arrays.asList(files).indexOf(k)],false);tx.commit();
        }
        expect(install(other,pack).skipped==1&&other.installed().size()==1,"Store-first duplicate");
        s=shelf();
        put(s.index,utf(row(7,"song").replace("HARD,10","CUSTOM,15+").replace("E.","I?private note\nE.")));
        put(s.local("song.xml"),utf(xml(2)));put(s.local("song.mp3"),audio);put(s.local("song.png"),picture);
        for(boolean notes:new boolean[]{false,true}){
            File f=s.export(idsOf(s.installed()),notes);
            try(ZipFile z=new ZipFile(f)){
                String index=new String(read(z.getInputStream(z.getEntry(INDEX)),4096),StandardCharsets.UTF_8);
                expect(index.contains("CUSTOM,15+;")&&index.contains("private note")==notes,"Grade or note visibility");
                expect(z.size()==4,"Separate preview");
            }
            Shelf copy=shelf();install(copy,bytes(f,100000));
            Chart c=copy.installed().get(0);
            expect(c.music.equals(c.preview)&&c.grades.get(0).equals("CUSTOM,15+"),"Round trip");
        }
        System.out.println("PASS Store aliases in both directions, notes opt-in, grade and preview round trip");
    }
    public static void main(String[] args)throws Exception{
        File temp=Files.createTempDirectory("ez-import-tests-").toFile();
        try{
            ImportTest t=new ImportTest(temp,Files.readAllBytes(Paths.get(args[0])));
            t.matching();t.failures();t.scanAndSave();t.identity();
        }finally{erase(temp);}
    }
}
