package org.dynamiteez.android;
import java.io.*;
import java.nio.file.Files;
import java.util.*;

public final class RepositoryTest {
    public static void main(String[] args)throws Exception{
        File catalog=new File(args[0]),pack=new File(args[1]),folder=new File(args[2]);
        if(!folder.mkdir())throw new IOException("Use an empty test location that does not already exist");
        Shelf shelf=new Shelf(folder,folder);
        shelf.catalog(Files.readAllBytes(catalog.toPath()));
        int n=shelf.remote.size();
        Packs test=new Packs(shelf,false,text->{});
        Shelf.Result once=test.repositoryFile(pack);
        if(once.added!=n||once.skipped!=0||once.broken!=0)throw new AssertionError("Unexpected first import count");
        byte[] index=Files.readAllBytes(shelf.index.toPath());
        List<Chart> stored=shelf.installed();
        if(stored.size()!=n)throw new AssertionError("Index row count");
        int maps=0,files=0;
        for(Chart row:stored){
            Chart original=shelf.byId.get(row.id);
            if(original==null||!row.grades.equals(original.grades)||!row.name.equals(original.name))throw new AssertionError(row.name);
            maps+=row.maps.size();int i=0;
            String[] src=original.files();
            for(String k:row.files()){
                if(shelf.local(k).length()!=shelf.files.getJSONArray(src[i++]).getLong(0))throw new AssertionError(k);
                files++;
            }
        }
        Shelf.Result twice=test.repositoryFile(pack);
        if(twice.added!=0||twice.skipped!=n||!Arrays.equals(index,Files.readAllBytes(shelf.index.toPath())))throw new AssertionError("Second import changed library");
        System.out.println("PASS "+n+" songs, "+maps+" maps, "+files+" files. Second pass skipped "+twice.skipped+".");
    }
}
