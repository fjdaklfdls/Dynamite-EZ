package org.dynamiteez.android;

import android.net.Uri;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.Charset;
import java.text.Normalizer;
import java.util.*;
import java.util.zip.*;
import static org.dynamiteez.android.Shelf.*;

// Archive names are lookup keys only. No archive path becomes a file on the device.
final class Packs {
    final Shelf shelf;
    final boolean allow;
    final Progress progress;
    Shelf.Batch batch;
    long expanded,packed;
    int headers,songs;
    boolean looseScan;
    static final class Limit extends IOException {Limit(String message){super(message);}}
    Packs(Shelf s,boolean placeholders,Progress p){shelf=s;allow=placeholders;progress=p;}
    static String normalized(String s){return Normalizer.normalize(s,Normalizer.Form.NFC);}
    static String lower(String s){return normalized(s).toLowerCase(Locale.ROOT);}
    static String relative(String s)throws IOException{
        s=s.replace('\\','/');
        while(s.startsWith("./"))s=s.substring(2);
        return path(s);
    }
    static String dir(String s){return s.substring(0,s.lastIndexOf('/')+1);}
    static String leaf(String s){return s.substring(s.lastIndexOf('/')+1);}
    static String stem(String s){
        s=leaf(s);if(lower(s).endsWith(".rnx"))s=s.substring(0,s.length()-4);
        int n=s.lastIndexOf('.');return n<0?s:s.substring(0,n);
    }
    static boolean use(String s){
        String k=lower(leaf(s));
        return !k.startsWith("._")&&(k.equals(INDEX)||k.equals("info.json")||suffix(k).matches("mp3|jpg|jpeg|png|xml|zip"));
    }
    Result run(List<Uri> items)throws Exception{
        try(Shelf.Batch tx=shelf.new Batch()){
            batch=tx;
            if(items==null)scan();
            else for(Uri u:items){
                check();progress.step("Reading chart archive…");
                File f=File.createTempFile("input-",".zip",shelf.cache);
                try{
                    try(InputStream in=shelf.context.getContentResolver().openInputStream(u);OutputStream out=new FileOutputStream(f)){
                        require(in!=null,"Could not open the ZIP");
                        packed+=copy(in,out,160000000L-packed);
                    }
                    archive(f,0);
                }finally{f.delete();}
            }
            progress.step("Updating the song list…");return tx.commit();
        }
    }
    // Only an exact match for the pinned catalog can use the full-library path.
    // All ZIP names stay virtual. We check each digest again when reading.
    Result repository(Uri item)throws Exception{
        shelf.load();
        Set<String> existing=shelf.owners(shelf.installed()).keySet();
        long total=0;
        for(Chart c:shelf.remote)if(!existing.contains(lower(c.id))){
            for(String k:c.files())total+=shelf.files.getJSONArray(k).getLong(0);
        }
        require(shelf.cache.getUsableSpace()>total+9000000000L,"Allow at least 18 GB free for a full import");
        File temp=File.createTempFile("repo-",".zip",shelf.cache);
        try{
            try(InputStream input=shelf.context.getContentResolver().openInputStream(item);OutputStream out=new FileOutputStream(temp)){
                require(input!=null,"Cannot open the selected archive");
                long copied=0,last=0;int n;byte[] part=new byte[131072];
                while((n=input.read(part))!=-1){
                    check();copied+=n;
                    require(copied<=10000000000L,"Repository ZIP exceeds 10 GB");
                    out.write(part,0,n);
                    if(copied-last>=32000000){
                        last=copied;progress.step("Copying the archive…  "+copied/1000000+" MB");
                    }
                }
            }
            require(shelf.cache.getUsableSpace()>total+150000000L,"Not enough free space for the songs");
            return repositoryFile(temp);
        }finally{temp.delete();}
    }
    Result repositoryFile(File temp)throws Exception{
            try(ZipFile zip=new ZipFile(temp);Shelf.Batch tx=shelf.new Batch()){
                progress.step("Matching repository files…");
                require(zip.size()<=30000,"Too many entries for a repository ZIP");
                String key=normalized(shelf.remote.get(0).music);
                Map<String,ZipEntry> paths=new HashMap<>();
                String base=null;
                Enumeration<? extends ZipEntry> e=zip.entries();
                while(e.hasMoreElements()){
                    check();ZipEntry z=e.nextElement();if(z.isDirectory())continue;
                    String k=normalized(relative(z.getName()));
                    require(paths.put(k,z)==null,"Duplicate repository filename");
                    if(k.equals(key)||k.endsWith("/"+key)){
                        require(base==null,"Multiple repositories in this ZIP");
                        base=path(k).substring(0,k.length()-key.length());
                    }
                }
                require(base!=null,"Choose the entire matching GitHub repository ZIP");
                final String prefix=base;
                for(Iterator<String> keys=shelf.files.keys();keys.hasNext();){
                    String k=keys.next();ZipEntry z=paths.get(prefix+normalized(path(k)));
                    require(z!=null&&z.getSize()==shelf.files.getJSONArray(k).getInt(0),"Wrong repository revision or missing file · "+leaf(k));
                }
                int i=0;
                for(Chart c:shelf.remote){
                    progress.step(++i+" / "+shelf.remote.size()+"   ·   "+c.name);
                    tx.item(c,k->{
                        ZipEntry z=paths.get(prefix+normalized(path(k)));
                        return known(zip.getInputStream(z),(int)z.getSize(),MEDIA);
                    },false);
                }
                progress.step("Installing the verified song library…");
                return tx.commit();
            }
    }
    void fail(String name,Exception x)throws Exception{
        if(x instanceof InterruptedIOException||x instanceof Limit||x instanceof ZipException)throw x;
        batch.result.skippedFile(leaf(name),x);
    }
    static ZipFile openZip(File file)throws IOException{
        try{return new ZipFile(file);}
        catch(ZipException|IllegalArgumentException x){
            // Older packers often wrote GBK entry names without a UTF-8 flag.
            if(!Charset.isSupported("GB18030"))throw x;
            return new ZipFile(file,Charset.forName("GB18030"));
        }
    }
    void archive(File file,int depth)throws Exception{
        require(depth<=3,"Too many nested ZIPs");
        try(ZipFile zip=openZip(file)){
            Map<String,ZipEntry> entries=new LinkedHashMap<>();
            Enumeration<? extends ZipEntry> e=zip.entries();
            while(e.hasMoreElements()){
                check();ZipEntry z=e.nextElement();require(++headers<=4096,"Too many ZIP entries");
                if(z.isDirectory())continue;
                String k=relative(z.getName());long n=z.getSize();
                require(n>=0&&n<=(lower(k).endsWith(".zip")?160000000:MEDIA),"Oversized entry");
                expanded+=n;require(expanded<=240000000L,"More than 240 MB after unpacking");
                String folder="/"+lower(dir(k));
                if(folder.contains("/__macosx/")||folder.contains("/.")||!use(k))continue;
                require(entries.put(k,z)==null,"Duplicate ZIP path");
            }
            Source src=k->{
                ZipEntry z=entries.get(k);require(z!=null,"Missing file · "+leaf(k));
                byte[] b;
                try{b=known(zip.getInputStream(z),(int)z.getSize(),MEDIA);}
                catch(InterruptedIOException cancelled){throw cancelled;}
                catch(IOException invalid){throw new ZipException("Could not read "+leaf(k));}
                CRC32 crc=new CRC32();crc.update(b);
                if(z.getCrc()!=crc.getValue())throw new ZipException("Damaged ZIP data · "+leaf(k));
                return b;
            };
            Set<String> names=new LinkedHashSet<>(entries.keySet());
            for(String k:entries.keySet())if(lower(k).endsWith(".zip")){
                names.remove(k);
                File f=File.createTempFile("pack-",".zip",shelf.cache);
                try{
                    ZipEntry z=entries.get(k);
                    CRC32 crc=new CRC32();
                    try(CheckedInputStream in=new CheckedInputStream(zip.getInputStream(z),crc);OutputStream out=new FileOutputStream(f)){
                        require(copy(in,out,z.getSize())==z.getSize()&&crc.getValue()==z.getCrc(),"Damaged nested ZIP");
                    }
                    archive(f,depth+1);
                }finally{f.delete();}
            }
            new Discovery(this,src).read(names);
        }
    }
    void scan()throws Exception{
        Set<String> names=new LinkedHashSet<>(),used=new HashSet<>();
        progress.step("Checking unknown levels…");
        batch.repairLevels();
        for(Chart c:batch.priorRows)for(String k:c.files())used.add(lower(k));
        int visited=0;
        try(java.util.stream.Stream<Path> walk=Files.walk(shelf.root.toPath(),12)){
            Iterator<Path> it=walk.iterator();
            while(it.hasNext()){
                check();Path p=it.next();require(++visited<=100000,"Too many files to scan");
                String name=shelf.root.toPath().relativize(p).toString().replace(File.separatorChar,'/');
                if(name.startsWith(".")||name.matches("EZ-[a-f0-9]{24}(-[a-f0-9-]+)?/.*")||dir(name).contains("/.")||name.equals(INDEX)||
                    used.contains(lower(name))||!use(name)||!Files.isRegularFile(p,LinkOption.NOFOLLOW_LINKS))continue;
                if(lower(name).endsWith(".zip")){
                    Shelf.Batch.Mark mark=batch.new Mark();
                    headers=songs=0;expanded=0;
                    try{require(Files.size(p)<=160000000L,"Oversized ZIP");archive(p.toFile(),0);}
                    catch(InterruptedIOException cancelled){throw cancelled;}
                    catch(Exception ex){
                        mark.rollback();
                        batch.result.skippedFile(leaf(name),ex);
                    }
                }else names.add(path(name));
            }
        }
        looseScan=true;
        new Discovery(this,k->bytes(shelf.local(k),MEDIA)).read(names);
    }
    void add(Chart c,Source src)throws Exception{
        if(!looseScan&&++songs>100)throw new Limit("Import up to 100 songs at a time");
        progress.step("Checking "+c.name);
        if(looseScan&&!c.maps.isEmpty()&&c.maps.size()==c.grades.size()&&!c.music.isEmpty()&&!c.cover.isEmpty()){
            String alias=shelf.matches().localMatch(shelf,c);
            if(!alias.isEmpty()&&batch.ids.contains(alias)){
                batch.result.skipped++;return;
            }
        }
        batch.item(c,src,allow);
    }
}
