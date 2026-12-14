package org.dynamiteez.android;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.*;

public final class StoreStatusTest {
    public static void main(String[] args)throws Exception{
        File dir=Files.createTempDirectory("ez-status-").toFile();
        try{
            Shelf shelf=new Shelf(dir,dir);
            shelf.catalog(Files.readAllBytes(new File(args[0]).toPath()));
            if(!Shelf.idsOf(shelf.installed()).isEmpty())throw new AssertionError("New library");
            String tera="62466c7bf7540216a08d4e2a",giga="5cded7500d164963024ecb37";
            if(!shelf.byId.get(tera).name.equals(shelf.byId.get(giga).name))
                throw new AssertionError("Expected same-name fixtures");
            String line="B."+tera.toUpperCase(Locale.ROOT)+"\nN?Helios\nE.\n";
            Files.write(shelf.index.toPath(),line.getBytes(StandardCharsets.UTF_8));
            Set<String> installed=Shelf.idsOf(shelf.installed());
            if(!installed.contains(tera)||installed.contains(giga))throw new AssertionError("Wrong chart");
            try(Shelf.Batch tx=shelf.new Batch()){
                tx.item(shelf.byId.get(tera),key->{throw new AssertionError("Fetched duplicate");},false);
                if(tx.commit().skipped!=1||!tx.ids.equals(installed))throw new AssertionError("Duplicate handling");
            }
            Files.delete(shelf.index.toPath());
            if(!Shelf.idsOf(shelf.installed()).isEmpty())throw new AssertionError("Removed song");
            if(!Shelf.idsOf(shelf.remote).equals(shelf.byId.keySet()))throw new AssertionError("Catalog ID mismatch");
            System.out.println("PASS empty, same-title, mixed case, duplicate, removed and full catalog.");
        }finally{Shelf.erase(dir);}
    }
}
