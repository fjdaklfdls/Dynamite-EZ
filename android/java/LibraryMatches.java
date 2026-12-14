package org.dynamiteez.android;

import java.io.*;
import java.security.MessageDigest;
import java.util.*;
import org.json.*;
import static org.dynamiteez.android.Shelf.*;

// Alias an older loose install only when every asset matches a single catalog
// record. Names and labels alone never establish identity. Preserve local IDs
// and score associations, and keep colliding official releases distinct.
final class LibraryMatches {
    private final Map<String,String> fingerprints=new HashMap<>();
    private final Set<String> sizes=new HashSet<>();
    private final Set<Long> musicSizes=new HashSet<>();
    private static String key(String[] parts){
        String[] ordered=parts.clone();
        Arrays.sort(ordered,3,ordered.length);
        return String.join(":",ordered);
    }
    LibraryMatches(Shelf shelf)throws JSONException{
        for(Chart c:shelf.remote){
            String[] paths=c.files(),lengths=new String[paths.length],hashes=new String[paths.length];
            for(int i=0;i<paths.length;i++){
                JSONArray meta=shelf.files.getJSONArray(paths[i]);
                lengths[i]=Long.toString(meta.getLong(0));hashes[i]=meta.getString(1);
                if(i==0)musicSizes.add(meta.getLong(0));
            }
            sizes.add(key(lengths));
            String signature=key(hashes);
            fingerprints.put(signature,fingerprints.containsKey(signature)?"":c.id);
        }
    }
    String catalogId(String[] hashes){
        return fingerprints.getOrDefault(key(hashes),"");
    }
    String localMatch(Shelf shelf,Chart song)throws Exception{
        String[] keys=song.files(),lengths=new String[keys.length];
        File[] paths=new File[keys.length];
        if(song.maps.isEmpty()||song.maps.size()>32||song.preview.isEmpty())return "";
        for(int i=0;i<keys.length;i++){
            paths[i]=shelf.local(keys[i]);
            long size=paths[i].length();
            if(size<=0||size>MEDIA||i==0&&!musicSizes.contains(size))return "";
            lengths[i]=Long.toString(size);
        }
        if(!sizes.contains(key(lengths)))return "";
        String[] hashes=new String[keys.length];
        byte[] buf=new byte[65536];
        MessageDigest h=MessageDigest.getInstance("SHA-256");
        for(int i=0;i<keys.length;i++){
            try(InputStream in=new FileInputStream(paths[i])){
                long count=0;
                for(int n;(n=in.read(buf))!=-1;){
                    check();count+=n;if(count>MEDIA)return "";h.update(buf,0,n);
                }
                if(count!=Long.parseLong(lengths[i]))return "";
            }
            hashes[i]=hex(h.digest());
        }
        return catalogId(hashes);
    }
}
