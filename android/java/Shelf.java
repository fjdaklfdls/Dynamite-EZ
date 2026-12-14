package org.dynamiteez.android;

import android.content.Context;
import android.graphics.*;
import android.net.Uri;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.regex.*;
import java.util.zip.*;
import org.json.*;

// The player keeps separate indexes per server. EZ changes only the active offline library.
final class Shelf {
    static final String INDEX="__rena_index_2";
    static final int MEDIA=63000000;
    final Context context;
    final File root,index,cache;
    final ArrayList<Chart> remote=new ArrayList<>();
    final Map<String,Chart> byId=new HashMap<>();
    final Map<String,String> levels=new HashMap<>();
    volatile JSONObject files;
    private LibraryMatches matches;
    String commit;
    Shelf(Context ctx){
        context=ctx;
        File external=ctx.getExternalFilesDir(null);
        root=new File(external!=null?external:ctx.getFilesDir(),"Explode");
        index=new File(root,INDEX);cache=new File(ctx.getCacheDir(),"EZ");
        cache.mkdirs();
        File[] old=cache.listFiles();
        if(old!=null)for(File file:old)if(file.isFile()&&file.lastModified()<System.currentTimeMillis()-86400000L)file.delete();
    }
    Shelf(File folder,File cache){
        context=null;root=folder;index=new File(root,INDEX);this.cache=cache;
    }
    synchronized void load()throws Exception{
        if(files!=null)return;
        catalog(read(context.getAssets().open("ez-catalog.json"),6000000));
    }
    void catalog(byte[] raw)throws Exception{
        JSONObject archive=new JSONObject(new String(raw,StandardCharsets.UTF_8));
        JSONObject entries=archive.getJSONObject("files");JSONArray list=archive.getJSONArray("songs");
        remote.clear();byId.clear();levels.clear();matches=null;
        commit=archive.getString("commit");require(commit.matches("[a-f0-9]{40}")&&list.length()==1510&&entries.length()==6666,"Incomplete catalog");
        for(int i=0;i<list.length();i++){
            Chart row=new Chart(list.getJSONObject(i),true);
            row.info="EDTA-gif / dynamite-charts-repository · "+commit;
            remote.add(row);byId.put(row.id,row);
            for(int j=0;j<row.maps.size();j++){
                String hash=entries.getJSONArray(row.maps.get(j)).getString(1),grade=row.grades.get(j);
                String before=levels.get(hash);levels.put(hash,before!=null&&!before.equals(grade)?"":grade);
            }
        }
        files=entries;
    }
    static void require(boolean ok,String msg)throws IOException{if(!ok)throw new IOException(msg);}
    static void check()throws InterruptedIOException{if(Thread.currentThread().isInterrupted())throw new InterruptedIOException("Cancelled");}
    static String sha(byte[] bytes)throws Exception{
        return hex(MessageDigest.getInstance("SHA-256").digest(bytes));
    }
    static String hex(byte[] h){
        StringBuilder s=new StringBuilder();for(byte b:h)s.append(Integer.toHexString(256+(b&255)).substring(1));return s.toString();
    }
    static byte[] read(InputStream input,int limit)throws IOException{
        try(InputStream i=input;ByteArrayOutputStream out=new ByteArrayOutputStream()){
            require(i!=null,"The selected file could not be opened");
            copy(i,out,limit);return out.toByteArray();
        }
    }
    static long copy(InputStream input,OutputStream out,long max)throws IOException{
        int n;long size=0;byte[] tmp=new byte[32768];
        while((n=input.read(tmp))!=-1){check();size+=n;require(size<=max,"File exceeds size limit");out.write(tmp,0,n);}
        return size;
    }
    static byte[] bytes(File f,int limit)throws IOException{
        require(f.isFile()&&f.length()<=limit,"Missing or oversized file · "+f.getName());
        return known(new FileInputStream(f),(int)f.length(),limit);
    }
    static byte[] known(InputStream input,int size,int limit)throws IOException{
        try(DataInputStream in=new DataInputStream(input)){
            require(size>=0&&size<=limit,"File exceeds size limit");
            byte[] b=new byte[size];in.readFully(b);
            require(in.read()==-1,"File changed during import");return b;
        }
    }
    static String path(String name)throws IOException{
        require(name!=null&&name.length()>0&&name.length()<1500&&!name.contains("\\")&&!name.startsWith("/")&&!name.matches("^[a-zA-Z]:/.*")&&name.indexOf(0)<0,"Unsafe path in chart");
        for(String piece:name.split("/",-1))require(!piece.isEmpty()&&!piece.equals(".")&&!piece.equals("..")&&!piece.contains("\r")&&!piece.contains("\n"),"Invalid chart filename");
        return name;
    }
    File local(String name)throws IOException{
        File f=new File(root,path(name));
        require(f.getCanonicalPath().startsWith(root.getCanonicalPath()+File.separator)&&!Files.isSymbolicLink(f.toPath()),"Invalid song path");
        return f;
    }
    static synchronized byte[] wrap(byte[] b,boolean encode)throws IOException{
        check();
        byte[] v=EZActivity.convert(b,encode);
        // Retry an empty engine response once. The result must still pass
        // the same media and chart checks as the first call.
        if(v==null||v.length==0){check();v=EZActivity.convert(b,encode);}
        require(v!=null&&v.length>0,"The game could not read a chart file");return v;
    }
    static byte[] plain(String key,byte[] b)throws IOException{return key.toLowerCase(Locale.ROOT).endsWith(".rnx")?wrap(b,false):b;}
    byte[] media(Chart c,boolean cover)throws Exception{
        return media(c,cover,null);
    }
    byte[] media(Chart c,boolean cover,String localCover)throws Exception{
        String k=cover?c.cover:c.music;
        if(c.builtin)return read(context.getAssets().open("BuiltInSets/001/"+(cover?"cover.png":"music.mp3")),MEDIA);
        // The installed index can also point to a pre-EZ folder. Only use
        // its cover after matching this exact catalog entry.
        if(cover&&c.remote&&files!=null&&c.id.matches("[a-f0-9]{24}")){
            String installed=localCover!=null?localCover:"EZ-"+c.id+"/cover."+suffix(k)+".rnx";
            try{
                File f=local(installed);
                JSONArray expected=files.optJSONArray(k);
                if(expected!=null&&f.isFile()&&expected.getLong(0)==f.length()){
                    byte[] saved=bytes(f,MEDIA);
                    if(verified(k,saved))return plain(k,saved);
                }
            }catch(IOException ignored){/* Fall back to the verified remote asset. */}
        }
        return plain(k,c.remote?(cover?remoteCover(k):fetch(k)):bytes(local(k),MEDIA));
    }
    // Only verified repository bytes go to the disposable app cache.
    private static final long COVER_LIMIT=64L*1024*1024;
    private long coverBytes=-1;
    private synchronized void saveCover(File target,byte[] b)throws IOException{
        File dir=target.getParentFile();
        if(b.length>COVER_LIMIT||(!dir.isDirectory()&&!dir.mkdirs()))return;
        if(coverBytes<0||coverBytes+b.length>COVER_LIMIT){
            File[] old=dir.listFiles();if(old==null)return;
            Arrays.sort(old,Comparator.comparingLong(File::lastModified));
            coverBytes=0;for(File f:old)coverBytes+=f.length();
            for(File f:old){
                if(coverBytes+b.length<=COVER_LIMIT)break;
                long size=f.length();if(f.delete())coverBytes-=size;
            }
            if(coverBytes+b.length>COVER_LIMIT)return;
        }
        File tmp=File.createTempFile("art-",".part",dir);
        try{
            Files.write(tmp.toPath(),b);
            long replaced=target.length();
            Files.move(tmp.toPath(),target.toPath(),StandardCopyOption.REPLACE_EXISTING);
            coverBytes+=b.length-replaced;
        }finally{tmp.delete();}
    }
    private byte[] remoteCover(String k)throws Exception{
        load();
        JSONArray meta=files.getJSONArray(k);
        String hash=meta.getString(1);
        require(hash.matches("[0-9a-f]{64}"),"Invalid cover digest");
        File saved=new File(new File(cache,"covers"),hash);
        try{
            if(saved.isFile()&&saved.length()==meta.getLong(0)){
                byte[] b=bytes(saved,MEDIA);
                if(verified(k,b))return b;
            }
        }catch(IOException ignored){}
        byte[] b=fetch(k,true);
        try{saveCover(saved,b);}catch(IOException ignored){/* A full cache must not prevent display. */}
        return b;
    }
    boolean verified(String k,byte[] b)throws Exception{
        if(k==null)return false;
        JSONArray meta=files.optJSONArray(k);
        return meta!=null&&b.length==meta.getInt(0)&&sha(b).equals(meta.getString(1));
    }
    byte[] fetch(String k)throws Exception{return fetch(k,false);}
    private byte[] fetch(String k,boolean art)throws Exception{
        load();JSONArray meta=files.optJSONArray(k);
        require(meta!=null&&meta.getInt(0)<=MEDIA,"Unknown archive file");
        URL url=new URL("https://raw.githubusercontent.com/EDTA-gif/dynamite-charts-repository/"+commit+"/Charts/"+Uri.encode(path(k),"/"));
        HttpURLConnection cn=(HttpURLConnection)url.openConnection();
        cn.setConnectTimeout(art?5500:12000);cn.setReadTimeout(art?9500:22000);cn.setInstanceFollowRedirects(false);
        try{
            require(cn.getResponseCode()==200,"GitHub returned HTTP "+cn.getResponseCode());
            byte[] b=known(cn.getInputStream(),meta.getInt(0),MEDIA);
            require(verified(k,b),"Download verification failed");return b;
        }finally{cn.disconnect();}
    }
    interface Source {byte[] open(String key)throws Exception;}
    interface Progress {void step(String s);}
    static final class Result {
        int skipped,added,broken,repaired,substituted;
        String first,reason;
        void skippedFile(String name,Exception ex){
            broken++;
            if(reason==null)reason=name+" · "+(ex.getMessage()==null?"unreadable file":ex.getMessage());
        }
    }
    static String suffix(String key){
        String s=key.toLowerCase(Locale.ROOT);if(s.endsWith(".rnx"))s=s.substring(0,s.length()-4);
        return s.substring(s.lastIndexOf('.')+1);
    }
    static void erase(File dir){
        if(dir==null)return;
        if(dir.isDirectory()&&!Files.isSymbolicLink(dir.toPath())){
            File[] rows=dir.listFiles();if(rows!=null)for(File child:rows)erase(child);
        }
        dir.delete();
    }
    List<Chart> installed()throws Exception{return index.exists()?Chart.parse(bytes(index,16000000)):new ArrayList<>();}
    // The store and the importer must agree, including on mixed-case legacy IDs.
    static Set<String> idsOf(List<Chart> rows){
        Set<String> ids=new HashSet<>();
        for(Chart c:rows)ids.add(c.id.toLowerCase(Locale.ROOT));
        return ids;
    }
    synchronized LibraryMatches matches()throws JSONException{
        if(matches==null)matches=new LibraryMatches(this);
        return matches;
    }
    Map<String,String> owners(List<Chart> rows)throws Exception{
        Map<String,String> result=new HashMap<>();
        for(String id:idsOf(rows))result.put(id,id);
        for(Chart c:rows){
            check();String id=c.id.toLowerCase(Locale.ROOT);
            if(id.isEmpty()||byId.containsKey(id))continue;
            try{
                String alias=matches().localMatch(this,c);
                if(!alias.isEmpty()&&!result.containsKey(alias))result.put(alias,id);
            }catch(InterruptedIOException cancel){throw cancel;}
            catch(IOException missing){/* Broken legacy rows cannot establish ownership. */}
        }
        return result;
    }
    static void put(File f,byte[] b)throws IOException{
        try(FileOutputStream out=new FileOutputStream(f)){out.write(b);out.getFD().sync();}
    }
    // Android runs all writers in this process. Only collect staging areas
    // with our exact name and marker, while no other writer can be active.
    static final AtomicBoolean writer=new AtomicBoolean();
    static final String MARKER=".ez-staging-v1";
    void cleanup(){
        if(!writer.compareAndSet(false,true))return;
        try{sweep();}finally{writer.set(false);}
    }
    private void sweep(){
        File[] dirs=root.listFiles((parent,name)->name.matches("\\.ez-import-(?:[0-9]{1,20}|[a-f0-9-]{36})"));
        if(dirs==null)return;
        for(File d:dirs){
            if(!d.isDirectory()||Files.isSymbolicLink(d.toPath()))continue;
            File mark=new File(d,MARKER);
            if(mark.isFile()&&!Files.isSymbolicLink(mark.toPath())&&mark.length()==0)erase(d);
        }
    }
    final class Batch implements AutoCloseable {
        final byte[] prior;
        final List<Chart> priorRows;
        byte[] updated;
        final Set<String> ids;
        final Map<String,String> owned;
        final ArrayList<String> newIds=new ArrayList<>();
        final ArrayList<File> pending=new ArrayList<>();
        final StringBuilder add=new StringBuilder();
        final File stage;
        final Result result=new Result();
        boolean committed,closed;
        Batch()throws Exception{
            load();require(root.isDirectory()||root.mkdirs(),"Storage unavailable");
            require(writer.compareAndSet(false,true),"Another library change is in progress");
            boolean ready=false;
            try{
                sweep();
                require(!Files.isSymbolicLink(index.toPath()),"Unsafe library index");
                prior=index.exists()?bytes(index,16000000):new byte[0];
                updated=prior;priorRows=Chart.parse(prior);
                owned=owners(priorRows);ids=new HashSet<>(owned.keySet());
                stage=new File(root,".ez-import-"+UUID.randomUUID());
                require(stage.mkdir(),"Cannot create staging area");
                require(new File(stage,MARKER).createNewFile(),"Cannot mark staging area");
                ready=true;
            }finally{if(!ready)writer.set(false);}
        }
        void record(String id,String localId){
            if(ids.add(id)){owned.put(id,localId);newIds.add(id);}
        }
        // A failed outer ZIP in Scan & Fix invalidates all of its children.
        final class Mark {
            final int dirs=pending.size(),chars=add.length(),keys=newIds.size();
            final int skipped=result.skipped,broken=result.broken,subs=result.substituted;
            final String first=result.first,reason=result.reason;
            void rollback(){
                while(pending.size()>dirs)erase(pending.remove(pending.size()-1));
                while(newIds.size()>keys){
                    String id=newIds.remove(newIds.size()-1);ids.remove(id);owned.remove(id);
                }
                add.setLength(chars);result.added=dirs;result.skipped=skipped;result.broken=broken;
                result.first=first;result.reason=reason;result.substituted=subs;
            }
        }
        void repairLevels()throws Exception{
            // Replace only the matching H? fields, including in a CRLF/BOM
            // library. No unknown field, local ID or path is reserialized.
            String text=new String(prior,StandardCharsets.UTF_8);
            Matcher lines=Pattern.compile("(?m)^\\ufeff?(B\\.|H\\?|E\\.)([^\\r\\n]*)").matcher(text);
            StringBuilder out=new StringBuilder();int offset=0,row=-1;boolean inside=false;
            while(lines.find()){
                check();String tag=lines.group(1);
                if(tag.equals("B.")){row++;inside=true;continue;}
                if(tag.equals("E.")){inside=false;continue;}
                if(!inside||!lines.group(2).contains(",-1"))continue;
                Chart c=priorRows.get(row);
                String[] grades=lines.group(2).split(";",-1);
                int count=grades.length-(grades[grades.length-1].isEmpty()?1:0);
                if(count!=c.maps.size()||count>32)continue;
                boolean changed=false;
                for(int i=0;i<count;i++)if(grades[i].endsWith(",-1")){
                    String k=c.maps.get(i);
                    try{
                        byte[] raw=bytes(local(k),18000000);
                        String grade=levels.get(sha(raw));
                        if(grade==null&&!Packs.lower(k).endsWith(".rnx"))grade=levels.get(sha(wrap(raw,true)));
                        if(grade!=null&&!grade.isEmpty()&&!grade.endsWith(",-1")){
                            grades[i]=grade;changed=true;result.repaired++;
                        }
                    }catch(InterruptedIOException cancel){throw cancel;}
                    catch(IOException missing){result.skippedFile(Packs.leaf(k),missing);}
                }
                if(changed){
                    out.append(text,offset,lines.start(2)).append(String.join(";",grades));
                    offset=lines.end(2);
                }
            }
            if(offset!=0)updated=out.append(text,offset,text.length()).toString().getBytes(StandardCharsets.UTF_8);
        }
        void item(Chart chart,Source source,boolean placeholders)throws Exception{
            check();require(chart.maps.size()>0&&chart.maps.size()<=32&&chart.maps.size()==chart.grades.size(),"Missing maps or levels");
            String[] keys=chart.files();String[] names=new String[keys.length];
            String id=chart.id.toLowerCase(Locale.ROOT);
            Chart canonical=byId.get(id);
            boolean official=canonical!=null&&canonical.maps.size()==chart.maps.size();
            if(chart.remote&&ids.contains(id)){result.skipped++;return;}
            int size=0;double duration=8;
            boolean substitute=false;
            String[] digests=new String[keys.length];
            StringBuilder hashes=new StringBuilder();
            File work=new File(stage,"part-"+UUID.randomUUID());require(work.mkdir(),"Cannot stage the song");
            try{
                for(int j=3;j<keys.length;j++){
                    check();require(suffix(keys[j]).equals("xml"),"Missing or incorrect XML path");
                    byte[] b=source.open(keys[j]);size+=b.length;require(size<=36000000,"Chart data too large");
                    String known=chart.remote?null:levels.get(sha(b));
                    official&=canonical!=null&&j-3<canonical.maps.size()&&verified(canonical.maps.get(j-3),b);
                    require(!chart.remote||official,"Chart verification failed");
                    if(!chart.remote){
                        byte[] xml=plain(keys[j],b);
                        duration=Math.max(duration,Chart.validate(xml));
                        hashes.append(sha(xml),0,24);
                        if(!keys[j].toLowerCase(Locale.ROOT).endsWith(".rnx")){
                            b=wrap(xml,true);if(known==null)known=levels.get(sha(b));
                        }
                        if(known!=null&&!known.isEmpty()&&chart.grades.get(j-3).endsWith(",-1"))chart.grades.set(j-3,known);
                    }
                    if(!chart.remote)digests[j]=sha(b);
                    names[j]="chart-"+j+".xml.rnx";put(new File(work,names[j]),b);
                }
                for(int i=0;i<3;i++){
                    boolean missing=keys[i]==null||keys[i].isEmpty();
                    if(i==2&&(missing||keys[i].equals(keys[0]))&&!chart.remote){
                        names[i]=names[0];digests[i]=digests[0];official=false;continue;
                    }
                    require(!missing||placeholders,"Missing music or cover. Choose placeholders to continue.");
                    require(missing||(i==1?suffix(keys[i]).matches("png|jpg|jpeg"):suffix(keys[i]).equals("mp3")),"Incorrect music or cover path");
                    substitute|=missing;
                    check();
                    byte[] b=missing?(i==1?black():silence(duration)):source.open(keys[i]);
                    String target=canonical==null?null:i==0?canonical.music:i==1?canonical.cover:canonical.preview;
                    official&=target!=null&&verified(target,b);
                    require(!chart.remote||official,"Music or cover verification failed");
                    boolean raw=missing||!keys[i].toLowerCase(Locale.ROOT).endsWith(".rnx");
                    String ext=missing?(i==1?"png":"mp3"):suffix(keys[i]);
                    if(!chart.remote){
                        byte[] decoded=raw?b:wrap(b,false);
                        if(i==1){
                            BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;
                            BitmapFactory.decodeByteArray(decoded,0,decoded.length,opt);
                            require(opt.outWidth>0&&opt.outHeight>0&&(long)opt.outWidth*opt.outHeight<=64000000,"Invalid cover");
                            ext=decoded[0]==(byte)137?"png":"jpg";
                        }else{
                            require(audioOK(decoded),"Invalid MP3");ext="mp3";
                            if(context!=null)AudioCheck.playable(decoded);
                            if(i==0)hashes.insert(0,sha(decoded).substring(0,24));
                        }
                        if(raw)b=wrap(decoded,true);
                        digests[i]=sha(b);
                    }
                    names[i]=(i==0?"music.":i==1?"cover.":"preview.")+ext+".rnx";
                    put(new File(work,names[i]),b);
                }
                if(!official){
                    require(!chart.remote,"Unexpected repository data");
                    id=sha(hashes.toString().getBytes(StandardCharsets.US_ASCII)).substring(0,24);
                }else chart=canonical;
                String alias=official||substitute?"":matches().catalogId(digests);
                if(ids.contains(id)||(!alias.isEmpty()&&ids.contains(alias))){result.skipped++;return;}
                require(priorRows.size()+pending.size()<Chart.MAX_ROWS,"Library full");
                String dir="EZ-"+id;
                if(new File(root,dir).exists())dir+="-"+UUID.randomUUID();
                String line=chart.line(dir+"/",id,names);
                File dst=new File(stage,dir);
                Files.move(work.toPath(),dst.toPath());
                pending.add(dst);record(id,id);if(!alias.isEmpty())record(alias,id);add.append(line);
                if(result.first==null)result.first=dir+"/"+names[0];
                if(substitute)result.substituted++;
                result.added++;
            }finally{erase(work);}
        }
        Result commit()throws Exception{
            require(!closed&&!committed,"Import is closed");
            if(pending.isEmpty()&&updated==prior)return result;
            check();File temp=new File(stage,"new-index");
            try(FileOutputStream out=new FileOutputStream(temp)){
                out.write(updated);if(updated.length>0&&add.length()>0)out.write(10);out.write(add.toString().getBytes(StandardCharsets.UTF_8));out.getFD().sync();
            }
            require(temp.length()<=16000000,"Index too large");
            List<Chart> staged=Chart.parse(bytes(temp,16000000));
            require(staged.size()==priorRows.size()+pending.size(),"Invalid staged library");
            for(int i=0;i<staged.size();i++){
                Chart c=staged.get(i);
                if(i<priorRows.size()){
                    Chart old=priorRows.get(i);
                    require(c.id.equals(old.id)&&Arrays.equals(c.files(),old.files()),"Original library changed");
                }else{
                    File dir=pending.get(i-priorRows.size());
                    require(c.maps.size()==c.grades.size()&&dir.getName().startsWith("EZ-"+c.id),"Invalid staged song");
                    for(String key:c.files())require(key.startsWith(dir.getName()+"/")&&new File(stage,path(key)).isFile(),"Missing staged file");
                }
            }
            ArrayList<File> moved=new ArrayList<>();
            try{
                for(File src:pending){
                    check();File dest=new File(root,src.getName());Files.move(src.toPath(),dest.toPath());moved.add(dest);
                }
                check();require(Arrays.equals(prior,index.exists()?bytes(index,16000000):new byte[0]),"Library changed. Try again.");
                Files.move(temp.toPath(),index.toPath(),StandardCopyOption.REPLACE_EXISTING,StandardCopyOption.ATOMIC_MOVE);
                committed=true;return result;
            }finally{if(!committed)for(File d:moved)erase(d);}
        }
        public void close(){
            if(closed)return;
            closed=true;
            try{erase(stage);}finally{writer.set(false);}
        }
    }
    static boolean audioOK(byte[] b){return AudioCheck.frames(b);}
    static byte[] black(){
        Bitmap b=Bitmap.createBitmap(32,32,Bitmap.Config.RGB_565);b.eraseColor(Color.BLACK);
        ByteArrayOutputStream stream=new ByteArrayOutputStream();b.compress(Bitmap.CompressFormat.PNG,100,stream);b.recycle();return stream.toByteArray();
    }
    static byte[] silence(double duration)throws IOException{
        require(duration>=0&&duration<=7190,"Chart too long for placeholder audio");
        byte[] frame={(byte)255,(byte)251,20,(byte)196,0,3,(byte)192,0,1,(byte)164,0,0,0,32,0,0,52,(byte)128,0,0,4};
        byte[] b=new byte[((int)(duration/.024)+1)*96];for(int i=0;i<b.length;i+=96)System.arraycopy(frame,0,b,i,frame.length);return b;
    }
    File export(Set<String> ids)throws Exception{return export(ids,false);}
    File export(Set<String> ids,boolean includeNotes)throws Exception{
        require(!ids.isEmpty()&&ids.size()<=100,"Select 1–100 songs");
        File f=File.createTempFile("Dynamite-EZ-",".zip",cache);
        boolean ok=false;
        try{
            Set<String> found=new HashSet<>();StringBuilder rows=new StringBuilder();
            try(ZipOutputStream zip=new ZipOutputStream(new BufferedOutputStream(new FileOutputStream(f)))){
                long total=0;
                for(Chart c:installed()){
                    if(!ids.contains(c.id))continue;
                    require(found.add(c.id)&&c.id.matches("[a-fA-F0-9]{24}"),"Ambiguous song ID");
                    String dir="Song-"+c.id+"/";String[] src=c.files(),dst=new String[src.length];
                    for(int i=0;i<src.length;i++){
                        String k=src[i];
                        if(i==2&&(k.isEmpty()||k.equals(src[0]))){dst[i]=dst[0];continue;}
                        String ext=suffix(k);require(i==1?ext.matches("jpg|jpeg|png"):i>=3?ext.equals("xml"):ext.matches("mp3|ogg"),"Invalid chart path");
                        byte[] b=bytes(local(k),MEDIA);total+=b.length;require(total<235000000,"Split this selection into smaller exports");
                        dst[i]="file"+i+"."+ext+(k.toLowerCase(Locale.ROOT).endsWith(".rnx")?".rnx":"");
                        zip.putNextEntry(new ZipEntry(dir+dst[i]));zip.write(b);zip.closeEntry();
                    }
                    rows.append(c.line(dir,c.id,dst,includeNotes));
                }
                require(found.equals(ids),"Some selections are missing");
                zip.putNextEntry(new ZipEntry(INDEX));zip.write(rows.toString().getBytes(StandardCharsets.UTF_8));zip.closeEntry();
            }
            require(f.length()<=160000000,"Split this selection into smaller exports");ok=true;return f;
        }finally{if(!ok)f.delete();}
    }
}
