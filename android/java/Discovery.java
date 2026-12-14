package org.dynamiteez.android;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.regex.*;
import org.json.*;
import static org.dynamiteez.android.Packs.*;
import static org.dynamiteez.android.Shelf.*;

// Resolve one archive (or one scan) without ever turning a supplied path into
// an output path. Index references take precedence over manifests and guesses.
final class Discovery {
    final Packs owner;
    final Source source;
    final Map<String,String> paths=new LinkedHashMap<>();
    final Set<String> claimed=new HashSet<>(),blocked=new HashSet<>();
    final Map<String,Folder> folders=new LinkedHashMap<>();
    static final Set<String> MEDIA_DIRS=new HashSet<>(Arrays.asList(
        "audio","music","art","assets","covers","images","maps","charts","map","chart","xml"));
    static final Pattern GRADE=Pattern.compile("(?i)(?:^|[\\s_\\-\\[(])(CASUAL|NORMAL|HARD|MEGA|GIGA|TERA|[CNHMGT](?=\\d)|(?<=_)[CNHMGT])\\s*(\\d{0,3})[\\])]?$");
    static final Pattern PREFIX=Pattern.compile("(?i)^\\[([CNHMGT]\\d{1,3})\\]\\s*(.*)$");
    static final Pattern PREVIEW=Pattern.compile("(?:^|[-_ ])preview$");
    static final Pattern LEVEL=Pattern.compile("-1|[0-9]{1,5}\\+?");
    static class Part {
        String title,tier="",level="-1";
        Part(String stem){
            title=stem;
            Matcher pre=PREFIX.matcher(stem);
            boolean tagged=pre.matches();
            Matcher m=GRADE.matcher(tagged?pre.group(1):stem);
            if(m.find()){
                title=tagged?pre.group(2):stem.substring(0,m.start()).trim();
                tier=m.group(1).toUpperCase(Locale.ROOT);
                if(tier.length()==1)tier=Chart.TIERS[1+"CNHMGT".indexOf(tier)];
                if(!m.group(2).isEmpty())level=m.group(2);
            }
        }
    }
    Discovery(Packs owner,Source source){this.owner=owner;this.source=source;}
    static String parent(String prefix){return prefix.isEmpty()?"":dir(prefix.substring(0,prefix.length()-1));}
    static String folderName(String prefix){return prefix.isEmpty()?"":leaf(prefix.substring(0,prefix.length()-1));}
    static String text(JSONObject o,String... keys)throws IOException{
        for(String key:keys)if(o.has(key)&&!o.isNull(key)){
            Object value=o.opt(key);
            require(value instanceof String||value instanceof Number,"Invalid "+key+" in info.json");
            if(!value.toString().isEmpty())return value.toString();
        }
        return "";
    }
    static String bare(String k){return lower(k).endsWith(".rnx")?k.substring(0,k.length()-4):k;}
    String exact(String name){
        String k=lower(name),value=paths.get(k);
        return value!=null?value:paths.getOrDefault(k+".rnx","");
    }
    String ref(String prefix,String rel)throws IOException{
        if(rel.isEmpty())return "";
        String k=relative(rel);
        String found=exact(prefix+k);
        if(found.isEmpty()&&!k.equals(k.trim())&&!k.trim().isEmpty())found=exact(prefix+path(k.trim()));
        if(!found.isEmpty()||k.contains("/"))return found;
        Folder f=folders.get(lower(prefix));
        if(f==null)return "";
        String hit=f.byLeaf.get(lower(bare(k)));
        require(hit==null||!hit.isEmpty(),"Ambiguous file · "+rel);
        return hit==null?"":hit;
    }
    void index(String k)throws Exception{
        for(Chart c:Chart.parse(source.open(k))){
            check();
            String[] fs=c.files();boolean any=false;String base=dir(k);
            try{
                for(int i=0;i<fs.length;i++){
                    fs[i]=ref(base,fs[i]);
                    if(!fs[i].isEmpty()){any=true;claimed.add(fs[i]);}
                }
                // A copied index may describe thousands of rows without their files.
                if(!any)continue;
                require(!c.maps.isEmpty()&&c.maps.size()==c.grades.size(),"Incomplete indexed chart");
                for(int i=3;i<fs.length;i++)require(!fs[i].isEmpty(),"Missing indexed map");
                c.music=fs[0];c.cover=fs[1];c.preview=fs[2];
                for(int j=3;j<fs.length;j++)c.maps.set(j-3,fs[j]);
                owner.add(c,source);
            }catch(Exception ex){owner.fail(c.name,ex);}
        }
    }
    void read(Set<String> keys)throws Exception{
        Set<String> ambiguous=new HashSet<>(),own=new HashSet<>(),audio=new HashSet<>(),xml=new HashSet<>();
        for(String k:keys){
            String key=lower(k),prefix=dir(key);
            if(paths.put(key,k)!=null)ambiguous.add(key);
            if(leaf(key).equals("info.json"))own.add(prefix);
            if(suffix(key).equals("mp3"))audio.add(prefix);
            if(suffix(key).equals("xml"))xml.add(prefix);
        }
        for(String key:ambiguous){
            if(!owner.looseScan)throw new IOException("Ambiguous filename · "+leaf(key));
            paths.remove(key);blocked.add(dir(key));
            owner.fail(key,new IOException("Ambiguous filename"));
        }
        for(String k:paths.values()){
            if(leaf(k).startsWith("."))continue;
            String prefix=dir(k),dirKey=lower(prefix);
            if(MEDIA_DIRS.contains(folderName(dirKey))&&!own.contains(dirKey)&&!(audio.contains(dirKey)&&xml.contains(dirKey)))
                prefix=parent(prefix);
            Folder f=folders.get(lower(prefix));
            if(f==null){f=new Folder(prefix);folders.put(lower(prefix),f);}
            f.put(k);
        }
        for(String k:paths.values())if(lower(leaf(k)).equals(INDEX)){
            try{index(k);}
            catch(Exception x){
                if(!owner.looseScan)throw x;
                blocked.add(lower(dir(k)));owner.fail(k,x);
            }
        }
        // Explicit paths may name files outside the usual media subdirectories.
        for(Folder f:folders.values())if(f.info!=null&&!f.blocked()){
            if(!f.maps.isEmpty()&&claimed.containsAll(f.maps))continue;
            try{f.manifest();}catch(Exception x){owner.fail(f.info,x);}
            claimed.addAll(f.maps);
        }
        for(Folder f:folders.values())if(f.info==null&&!f.blocked()){
            try{f.loose();}catch(Exception x){owner.fail(f.prefix+"charts",x);}
        }
    }

    final class Folder {
        final String prefix;
        String info;
        final ArrayList<String> maps=new ArrayList<>();
        final Map<String,String> music=new LinkedHashMap<>(),art=new LinkedHashMap<>(),previews=new LinkedHashMap<>(),byLeaf=new HashMap<>();
        Folder(String prefix){this.prefix=prefix;}
        boolean blocked(){
            for(String p=lower(prefix);;p=parent(p)){
                if(Discovery.this.blocked.contains(p))return true;
                if(p.isEmpty())return false;
            }
        }
        void put(String k){
            String name=lower(leaf(k)),base=lower(stem(k));
            if(name.equals("info.json")){info=k;return;}
            insert(byLeaf,bare(name),k);
            switch(suffix(k)){
            case "xml":maps.add(k);break;
            case "mp3":
                Matcher p=PREVIEW.matcher(base);
                if(p.find())insert(previews,base.substring(0,p.start()),k);
                else insert(music,base,k);
                break;
            case "jpg":case "jpeg":case "png":insert(art,base,k);break;
            }
        }
        void insert(Map<String,String> lookup,String key,String file){
            if(lookup.put(key,file)!=null)lookup.put(key,"");
        }
        String pick(Map<String,String> lookup,boolean fallback,String... keys)throws IOException{
            for(String key:keys){
                String k=lookup.get(lower(key));
                if(k!=null&&!claimed.contains(k)){require(!k.isEmpty(),"Ambiguous asset · "+key);return k;}
            }
            if(!fallback)return "";
            String hit="";
            for(String k:lookup.values())if(!claimed.contains(k)){
                require(hit.isEmpty()&&!k.isEmpty(),"Multiple matching assets. Specify filenames in info.json.");
                hit=k;
            }
            return hit;
        }
        String match(String key,String type)throws Exception{
            String hit=ref(prefix,key);
            require(hit.isEmpty()||suffix(hit).matches(type),"Invalid asset type · "+key);
            return hit;
        }
        String mapFor(String tier,String key,int count)throws Exception{
            if(!key.isEmpty())return match(key,"xml");
            String hit=match(tier+".xml","xml");
            if(!hit.isEmpty())return hit;
            if(count==1&&maps.size()==1)return maps.get(0);
            for(String m:maps)if(new Part(stem(m)).tier.equals(tier)){
                require(hit.isEmpty(),"Ambiguous "+tier+" map");hit=m;
            }
            return hit;
        }
        void manifest()throws Exception{
            byte[] raw=source.open(info);require(raw.length<=1000000,"Metadata exceeds 1 MB");
            String json=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(raw)).toString();
            JSONObject o=new JSONObject(json.startsWith("\ufeff")?json.substring(1):json);
            Chart c=new Chart();
            c.name=text(o,"musicName","title","name");
            c.artist=text(o,"musicComposer","composer","artist");
            c.noter=text(o,"noterName","charter","noter");
            Object d=o.has("difficulties")?o.opt("difficulties"):o.opt("charts");
            if(d!=null){
                JSONObject dict=d instanceof JSONObject?(JSONObject)d:null;
                JSONArray array=d instanceof JSONArray?(JSONArray)d:null;
                require(dict!=null||array!=null,"Expected a difficulty list or object");
                List<String> keys=new ArrayList<>();
                if(dict!=null){
                    for(Iterator<String> i=dict.keys();i.hasNext();)keys.add(i.next());
                    Collections.sort(keys,Comparator.comparingInt(s->Arrays.asList(Chart.TIERS).indexOf(s.toUpperCase(Locale.ROOT))));
                }
                int count=dict!=null?keys.size():array.length();
                require(count<=32,"Too many difficulties");
                for(int i=0;i<count;i++){
                    Object spec=dict!=null?dict.opt(keys.get(i)):array.opt(i);
                    JSONObject entry=spec instanceof JSONObject?(JSONObject)spec:null;
                    require(entry!=null||dict!=null&&(spec instanceof Number||spec instanceof String),"Invalid chart entry");
                    String tier=(dict!=null?keys.get(i):text(entry,"difficulty","name","type")).trim().toUpperCase(Locale.ROOT);
                    require(Arrays.asList(Chart.TIERS).indexOf(tier)>0,"Unknown difficulty · "+tier);
                    String level=entry!=null?text(entry,"level","rating").trim():String.valueOf(spec).trim();
                    if(level.isEmpty())level="-1";
                    require(LEVEL.matcher(level).matches(),"Invalid level · "+tier);
                    String m=mapFor(tier,entry==null?"":text(entry,"file","path","map","mapFile"),count);
                    require(!m.isEmpty()&&!claimed.contains(m)&&!c.maps.contains(m),"Missing or reused map · "+tier);
                    c.maps.add(m);c.grade(tier,level);
                }
            }
            if(c.maps.isEmpty()){
                for(String m:maps)if(!claimed.contains(m))guess(c,m);
            }
            require(!c.maps.isEmpty(),"No matching XML in info.json");
            claimed.addAll(c.maps);
            String song=text(o,"musicFile","music","audio"),cover=text(o,"cover","coverFile","image"),preview=text(o,"previewFile","preview");
            c.music=song.isEmpty()?pick(music,true,"music","song"):match(song,"mp3");
            c.cover=cover.isEmpty()?pick(art,true,"cover","bg"):match(cover,"jpg|png|jpeg");
            c.preview=preview.isEmpty()?pick(previews,true,"",stem(c.music)):match(preview,"mp3");
            if(c.name.isEmpty())c.name=label(c,folderName(prefix));
            for(String m:maps)if(!claimed.contains(m))owner.fail(m,new IOException("Not listed in info.json"));
            owner.add(c,source);
        }

        String label(Chart c,String title){
            if(title.isEmpty()&&!c.music.isEmpty())title=stem(c.music);
            if(title.isEmpty()&&!c.maps.isEmpty())title=stem(c.maps.get(0));
            return title.isEmpty()?"Untitled":title;
        }
        void guess(Chart c,String k){
            Part p=new Part(stem(k)),folder=new Part(folderName(prefix));
            if(p.level.equals("-1")&&(p.tier.isEmpty()||p.tier.equals(folder.tier))&&!folder.tier.isEmpty()){
                p.tier=folder.tier;p.level=folder.level;
            }
            c.maps.add(k);c.grade(p.tier.isEmpty()?"GIGA":p.tier,p.level);
        }
        void loose()throws Exception{
            if(maps.isEmpty())return;
            Map<String,List<String>> groups=new LinkedHashMap<>();
            Collections.sort(maps,String.CASE_INSENSITIVE_ORDER);
            for(String m:maps)if(!claimed.contains(m)){
                String stem=stem(m),name=new Part(stem).title;
                if(music.containsKey(lower(stem)))name=stem;
                groups.computeIfAbsent(lower(name),key->new ArrayList<>()).add(m);
            }
            for(Map.Entry<String,List<String>> group:groups.entrySet()){
                String key=group.getKey();
                try{
                    Chart c=new Chart();
                    for(String k:group.getValue())guess(c,k);
                    String first=stem(c.maps.get(0));
                    String title=key.equals(lower(first))?first:new Part(first).title;
                    // A distinct matching cover also identifies a song that lacks audio.
                    // A shared fallback must never merge two different logical titles.
                    boolean one=groups.size()==1,anonymous=key.isEmpty();
                    boolean otherPair=false;
                    if(one&&!anonymous)for(String base:music.keySet())
                        if(art.containsKey(base)&&!base.equals(key)&&!base.equals("music")&&!base.equals("song"))otherPair=true;
                    boolean fallback=one&&!otherPair;
                    c.music=pick(music,fallback&&!art.containsKey(key),one?
                        new String[]{key,"music","song"}:new String[]{key});
                    c.cover=pick(art,fallback,one?new String[]{key,"cover","bg"}:new String[]{key});
                    c.preview=pick(previews,one,one?new String[]{key,""}:new String[]{key});
                    c.name=label(c,title.isEmpty()?folderName(prefix):title);
                    owner.add(c,source);
                }catch(Exception ex){owner.fail(group.getValue().get(0),ex);}
            }
        }
    }
}
