package org.dynamiteez.android;

// Standalone test activity with no game in the APK. Run only in a disposable AVD.
public final class NetProbe extends android.app.Activity {
    protected void onCreate(android.os.Bundle state){
        super.onCreate(state);
        new Thread(()->{
            try{
                Shelf shelf=new Shelf(this);
                shelf.load();
                Chart song=shelf.byId.get("5d6fddc34015e81dde37e76d");
                if(song==null||song.maps.size()!=2)throw new AssertionError("Missing Rainbow Socialism");
                for(int i=0;i<2;i++){
                    try(Shelf.Batch batch=shelf.new Batch()){
                        batch.item(song,k->{
                            byte[] b=shelf.fetch(k);
                            android.util.Log.i("EZProbe","Verified "+k+" "+b.length);return b;
                        },false);
                        Shelf.Result r=batch.commit();
                        if(r.added!=1-i||r.skipped!=i)throw new AssertionError("Duplicate detection");
                    }
                }
                if(shelf.installed().size()!=1)throw new AssertionError("Library count");
                android.util.Log.i("EZProbe","PASS verified chart download + duplicate");
            }catch(Throwable t){android.util.Log.e("EZProbe","FAIL",t);}
            runOnUiThread(this::finish);
        }).start();
    }
}
