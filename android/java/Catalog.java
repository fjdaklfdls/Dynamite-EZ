package org.dynamiteez.android;

import android.app.Activity;
import android.content.*;
import android.graphics.*;
import android.net.Uri;
import android.text.*;
import android.util.*;
import android.view.*;
import android.view.inputmethod.InputMethodManager;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import static org.dynamiteez.android.EZActivity.*;
import static org.dynamiteez.android.Shelf.*;

final class Catalog {
    final EZActivity a;
    final Shelf shelf;
    boolean open,busy,store,selecting;
    FrameLayout page;
    GridView grid;
    TextView status;
    Button sort;
    EditText search;
    EZActivity.Rail rail;
    List<Chart> local=Collections.emptyList(),shown=new ArrayList<>();
    final Set<String> selected=new LinkedHashSet<>();
    Map<String,String> downloaded=Collections.emptyMap();
    Map<String,String> storeCovers=Collections.emptyMap();
    final int[] anchors={0,0},order={0,0};
    final String[] query={"",""};
    int mode(){return store?1:0;}
    int cellHeight,cols;
    File export;
    volatile int generation;
    final ExecutorService art=Executors.newFixedThreadPool(2);
    final HashSet<String> fetching=new HashSet<>(),failedArt=new HashSet<>();
    Button retryArt;
    // Cancel obsolete work before decrypting covers. The slider may cross
    // hundreds of rows in one swipe, but only the resting grid needs images.
    final Runnable requestCovers=this::loadVisible;
    void loadVisible(){
        if(!open||grid==null||!a.running)return;
        for(int i=0;i<grid.getChildCount();i++){
            View child=grid.getChildAt(i);
            if(child instanceof Tile)request((Tile)child);
        }
    }
    void deferCovers(){
        a.ui.removeCallbacks(requestCovers);
        a.ui.postDelayed(requestCovers,68);
    }
    void request(Tile tile){
        Chart c=tile.bound;String key=tile.key;
        if(c==null||c.cover.isEmpty()||tile.image.getDrawable()!=null)return;
        Bitmap cached=covers.get(key);
        if(cached!=null){tile.image.setImageBitmap(cached);return;}
        if(art.isShutdown()||failedArt.contains(key)||!fetching.add(key))return;
        int ticket=generation;
        String installed=c.remote?storeCovers.get(c.id):null;
        art.execute(()->{
            Bitmap loaded=null;
            try{
                if(generation!=ticket||!key.equals(tile.key))return;
                byte[] b=shelf.media(c,true,installed);
                if(generation!=ticket)return;
                BitmapFactory.Options o=new BitmapFactory.Options();
                o.inJustDecodeBounds=true;
                BitmapFactory.decodeByteArray(b,0,b.length,o);
                require(o.outWidth>0&&o.outHeight>0&&(long)o.outWidth*o.outHeight<=64000000,"Invalid image");
                o.inJustDecodeBounds=false;o.inSampleSize=1;
                while(Math.max(o.outWidth,o.outHeight)/o.inSampleSize>620)o.inSampleSize*=2;
                loaded=BitmapFactory.decodeByteArray(b,0,b.length,o);
                if(loaded!=null)covers.put(key,loaded);
            }catch(Exception ignored){/* The title and badge work offline. */}
            finally{
                Bitmap result=loaded;
                a.ui.post(()->{
                    fetching.remove(key);
                    if(!open||grid==null)return;
                    if(result==null){
                        if(ticket!=generation||!key.equals(tile.key))deferCovers();
                            else if(store&&c.remote&&failedArt.add(key))update();
                        return;
                    }
                    for(int i=0;i<grid.getChildCount();i++){
                        View v=grid.getChildAt(i);
                        if(v instanceof Tile&&key.equals(((Tile)v).key))((Tile)v).image.setImageBitmap(result);
                    }
                });
            }
        });
    }
    final LruCache<String,Bitmap> covers=new LruCache<String,Bitmap>(12582912){
        protected int sizeOf(String k,Bitmap b){return b.getByteCount();}
    };
    final String[] orders={"Default","Title A–Z","Title Z–A","Level ↑","Level ↓"};
    Catalog(EZActivity a){this.a=a;shelf=new Shelf(a);a.worker.execute(shelf::cleanup);}
    interface Task {void run()throws Exception;}
    void work(String title,Task task){
        if(busy)return;
        hideKeyboard();busy=true;a.root.setKeepScreenOn(true);
        TextView label=a.label(title,15,LIGHT);progress=label;a.sheet(label,410,82,true);
        a.worker.execute(()->{
            try{task.run();}
            catch(Exception ex){
                Log.w(TAG,"Library request failed",ex);
                done(()->message("Could not finish",ex.getMessage()==null?"Check the selected files.":ex.getMessage()));
            }
        });
    }
    TextView progress;
    volatile String progressText;
    final Runnable updateProgress=()->{if(progress!=null)progress.setText(progressText);};
    void progress(String text){
        progressText=text;
        a.ui.removeCallbacks(updateProgress);
        a.ui.post(updateProgress);
    }
    void done(Runnable end){
        a.ui.post(()->{busy=false;progress=null;if(a.isDestroyed())return;a.root.setKeepScreenOn(false);a.dismiss();end.run();});
    }
    void hideKeyboard(){
        if(search!=null)((InputMethodManager)a.getSystemService(Context.INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(search.getWindowToken(),0);
    }
    void message(String title,String body){
        LinearLayout box=a.line(true);a.row(box,a.label(title,18,MINT),32);
        TextView t=a.label(body,14,LIGHT);t.setMaxLines(5);t.setEllipsize(TextUtils.TruncateAt.END);a.row(box,t,106);
        a.row(box,a.btn("Close",a::dismiss),43);a.sheet(box,440,224,true);
    }
    void selectedRow(int id,java.util.function.Consumer<Chart> ready){
        if(id<0||opening||busy||!a.running)return;
        opening=true;int token=++request;
        if(!a.job(()->{
            String[][] data=EZActivity.readRows(id,false);
            a.ui.post(()->{
                if(token!=request)return;
                opening=false;
                if(!a.running||a.state!=1||a.chosen!=id||open)return;
                if(data==null||data.length!=1){a.toast("Select the song again");return;}
                ready.accept(new Chart(data[0],id));
            });
        }))opening=false;
    }
    int request;
    boolean opening;
    boolean snapshot;
    void load(boolean reuse,Runnable after){
        if(!a.running){opening=false;return;}
        opening=true;int token=++request;
        boolean valid=reuse&&snapshot&&!local.isEmpty();
        snapshot=false;
        if(!a.job(()->{
            String[][] data=EZActivity.readRows(-1,valid);
            a.ui.post(()->{
                if(token!=request)return;
                opening=false;
                if(a.state!=1||!a.running)return;
                if(data==null){if(pendingResult!=null)finishRefresh(false);else a.toast("Enter Single Play first");return;}
                if(!(valid&&data.length==1&&data[0]==null)){
                    ArrayList<Chart> fresh=new ArrayList<>(data.length);
                    for(int i=0;i<data.length;i++)fresh.add(new Chart(data[i],i));
                    local=fresh;
                }
                snapshot=true;after.run();
            });
        })){opening=false;if(pendingResult!=null)finishRefresh(false);}
    }
    void show(){
        if(open||busy||opening)return;
        load(true,()->{store=false;open=true;build();a.coverPlayer(true);});
    }
    void save(){if(grid!=null)anchors[mode()]=grid.getFirstVisiblePosition();}
    void resize(){if(open){save();build();}}
    void close(){
        if(a.state!=1)snapshot=false;
        if(open)a.coverPlayer(false);
        a.ui.removeCallbacks(requestCovers);
        generation++;save();hideKeyboard();open=false;store=false;selecting=false;selected.clear();
        if(page!=null)a.root.removeView(page);page=null;grid=null;search=null;status=null;sort=null;rail=null;
    }
    void back(){
        if(busy)return;
        if(selecting){save();selecting=false;selected.clear();build();}
        else if(store){save();store=false;build();}else close();
    }
    void store(){
        save();work("Opening Chart Store…",()->{
            shelf.load();
            // Read the full index once off the UI thread. Single Play can be filtered.
            List<Chart> rows=shelf.installed();
            Map<String,String> ids=shelf.owners(rows),paths=new HashMap<>(),artwork=new HashMap<>();
            for(Chart c:rows)paths.put(Packs.lower(c.id),c.cover);
            for(Map.Entry<String,String> alias:ids.entrySet())artwork.put(alias.getKey(),paths.get(alias.getValue()));
            done(()->{if(open){downloaded=ids;storeCovers=artwork;store=true;build();}});
        });
    }
    void build(){
        hideKeyboard();if(page!=null)a.root.removeView(page);
        page=new FrameLayout(a);page.setClickable(true);page.setBackgroundColor(0xff091322);
        a.root.addView(page,new FrameLayout.LayoutParams(-1,-1));
        LinearLayout outer=a.line(true);
        a.place(page,outer,a.left+a.dp(7),a.top+a.dp(8),a.width-a.dp(14),a.height-a.dp(12));
        LinearLayout header=a.line(false);
        if(a.fpsLayout!=null)header.setPadding(a.fpsLayout.headerInset(),0,0,0);
        a.row(outer,header,43);
        a.cell(header,a.btn(selecting?"Cancel":"‹  Back",this::back),a.dp(72),-1,0);
        search=a.style(new EditText(a),query[mode()],15,LIGHT);
        search.setHint(store?"Search Chart Store":"Search songs");search.setHintTextColor(MUTED);
        search.setSingleLine();search.setGravity(Gravity.CENTER_VERTICAL);
        search.setBackground(a.box(0xff19263b,0x99607698,12));search.setPadding(a.dp(12),0,a.dp(8),0);
        search.setImeOptions(0x10000003);search.setOnEditorActionListener((v,id,e)->{hideKeyboard();return true;});
        search.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence s,int i,int n,int m){}
            public void onTextChanged(CharSequence s,int i,int b,int n){query[mode()]=s.toString();filter(0);}
            public void afterTextChanged(Editable e){}
        });
        a.share(header,search);sort=a.btn(orders[order[mode()]],this::sort);
        a.cell(header,sort,a.dp(92),-1,0);
        if(!selecting&&!store){
            a.cell(header,a.btn("Files",this::files),a.dp(68),-1,0);
            a.cell(header,a.accent("Chart Store",this::store),a.dp(105),-1,0);
        }else if(selecting)a.cell(header,a.accent("Save ZIP",this::export),a.dp(104),-1,0);
        else {
            retryArt=a.btn("Retry covers",()->{failedArt.clear();update();deferCovers();});
            a.cell(header,retryArt,a.dp(113),-1,0);
        }
        status=a.label("",12,MUTED);a.row(outer,status,20);
        LinearLayout area=a.line(false);a.cell(outer,area,-1,0,1);
        grid=new GridView(a);cols=Math.min(8,Math.max(3,(a.w()-62)/154));
        grid.setNumColumns(cols);grid.setHorizontalSpacing(a.dp(7));grid.setVerticalSpacing(a.dp(7));
        grid.setStretchMode(GridView.STRETCH_COLUMN_WIDTH);grid.setVerticalScrollBarEnabled(false);
        cellHeight=a.dp(Math.min(193,Math.round((a.w()-65f)/cols*.83f)));
        grid.setOnItemClickListener((p,v,i,id)->{if(i<shown.size())tap(shown.get(i));});
        a.share(area,grid);rail=new EZActivity.Rail(a,v->{
            int rows=(shown.size()+cols-1)/cols;
            int last=Math.max(0,rows-Math.max(1,grid.getHeight()/(cellHeight+a.dp(7))));
            grid.setSelection(Math.round(v*last)*cols);
        });
        a.cell(area,rail,a.dp(38),-1,0);
        grid.setOnScrollListener(new AbsListView.OnScrollListener(){
            public void onScrollStateChanged(AbsListView v,int state){if(state==1)hideKeyboard();}
            public void onScroll(AbsListView v,int i,int n,int total){
                if(v!=grid||rail==null)return;
                rail.display(i+n>=total&&i>0?1f:i/(float)Math.max(1,total-n));
            }
        });
        header.setFocusableInTouchMode(true);header.requestFocus();filter(anchors[mode()]);
    }
    void sort(){
        LinearLayout list=a.line(true);
        for(int i=0;i<orders.length;i++){int choice=i;
            a.row(list,a.btn(orders[i],()->{
                a.dismiss();order[mode()]=choice;sort.setText(orders[choice]);filter(0);
            }),41);
        }
        a.row(list,a.btn("Close",a::dismiss),40);a.sheet(list,300,300,true);
    }
    void update(){
        if(store&&retryArt!=null)retryArt.setVisibility(failedArt.isEmpty()?View.GONE:View.VISIBLE);
        status.setText(selecting?selected.size()+" selected  ·  Tap local songs to include them":
            store?shown.size()+" songs  ·  EDTA-gif / dynamite-charts-repository  ·  "+(failedArt.isEmpty()?"Downloads need GitHub":"Some covers unavailable. Check GitHub access."):
            shown.size()+(shown.size()==1?" song":" songs")+"  ·  Tap a cover to select it in Single Play");
    }
    void filter(int top){
        if(grid==null)return;
        generation++;failedArt.clear();String q=Packs.lower(query[mode()]).trim();shown.clear();
        for(Chart c:store?shelf.remote:local)
            if((!selecting||!c.builtin)&&c.matches(q))shown.add(c);
        int sort=order[mode()];
        if(sort!=0)Collections.sort(shown,(x,y)->{
            int diff=x.name.compareToIgnoreCase(y.name);
            if(sort<3)return sort==1?diff:-diff;
            if(x.level==y.level)return diff;
            if(x.level<0||y.level<0)return x.level<0?1:-1;
            return sort==3?x.level-y.level:y.level-x.level;
        });
        update();
        if(grid.getAdapter()==null)grid.setAdapter(new Cards());
        else ((Cards)grid.getAdapter()).notifyDataSetChanged();
        grid.setSelection(Math.max(0,Math.min(top,shown.size()-1)));
    }
    static final int[] colors={0xff657387,0xff388e3c,0xff0091ea,0xffdf413b,0xff6a1b9a,0xffa6a6a6,0xff13162a};
    class Tile extends FrameLayout{
        ImageView image=new ImageView(a);
        volatile String key;
        Chart bound;
        int theme=-1,difficulty=-1;
        TextView label=a.label("",14,LIGHT),level=a.label("",12,LIGHT),installed;
        Tile(){
            super(a);setLayoutParams(new AbsListView.LayoutParams(-1,cellHeight));
            setClipToOutline(true);image.setScaleType(ImageView.ScaleType.CENTER_CROP);
            a.place(this,image,0,0,-1,cellHeight-a.dp(34));
            label.setSingleLine();label.setEllipsize(TextUtils.TruncateAt.END);
            label.setTypeface(Typeface.DEFAULT_BOLD);
            a.place(this,label,0,cellHeight-a.dp(34),-1,a.dp(34));
            level.setTypeface(Typeface.DEFAULT_BOLD);a.place(this,level,a.dp(7),a.dp(7),a.dp(84),a.dp(24));
            level.setSingleLine(true);level.setAutoSizeTextTypeUniformWithConfiguration(a.dp(8),a.dp(12),1,0);
            if(store){
                installed=a.label("✓  Downloaded",12,MINT);
                installed.setTypeface(Typeface.DEFAULT_BOLD);installed.setSingleLine();
                installed.setPadding(a.dp(8),0,a.dp(8),0);
                installed.setBackground(a.box(0xf3092229,0xdc63edcf,12));
                a.place(this,installed,a.dp(7),cellHeight-a.dp(65),LayoutParams.WRAP_CONTENT,a.dp(24));
            }
        }
    }
    class Cards extends BaseAdapter{
        public int getCount(){return shown.size();}
        public Chart getItem(int n){return shown.get(n);}
        public long getItemId(int n){return n;}
        public View getView(int n,View old,ViewGroup parent){
            Chart c=shown.get(n);Tile t=old instanceof Tile?(Tile)old:new Tile();
            boolean picked=selecting?selected.contains(c.id):!store&&c.index>=0&&c.index==a.chosen;
            int theme=picked?1:0;
            if(t.theme!=theme){
                t.theme=theme;t.setBackground(a.box(picked?MINT:0xff1d2d44,0,11));
                t.label.setTextColor(picked?DARK:LIGHT);
            }
            if(t.difficulty!=c.tier){
                t.difficulty=c.tier;t.level.setBackground(a.box(colors[c.tier],0xdde8edff,12));
            }
            t.label.setText(selecting&&picked?"✓  "+c.name:c.name);
            t.level.setText(c.badge());
            if(t.installed!=null)t.installed.setVisibility(downloaded.containsKey(c.id)?View.VISIBLE:View.GONE);
            String key=(c.remote?"store:":"song:")+c.cover;
            if(!key.equals(t.key)){
                t.key=key;
                Bitmap existing=covers.get(key);
                if(existing==null)t.image.setImageDrawable(null);
                else t.image.setImageBitmap(existing);
            }
            t.bound=c;
            if(t.image.getDrawable()==null&&!c.cover.isEmpty())deferCovers();
            return t;
        }
    }
    void tap(Chart c){
        if(selecting){
            if(!selected.remove(c.id)){
                if(selected.size()>=100){a.toast("Up to 100 songs per ZIP");return;}
                selected.add(c.id);
            }
            ((BaseAdapter)grid.getAdapter()).notifyDataSetChanged();update();return;
        }
        if(!c.remote){
            a.dispatch(2,c.index,new float[16],(s,f)->{close();a.ui.postDelayed(()->a.send(4,0,0),260);});return;
        }
        boolean owned=downloaded.containsKey(c.id);
        LinearLayout box=a.line(true);
        a.row(box,a.label(c.name,19,MINT),48);a.row(box,a.label(c.artist+"  ·  "+c.badge(),14,LIGHT),38);
        a.row(box,a.label(owned?"✓  Downloaded":"Verified download from GitHub  ·  Unranked",13,owned?MINT:MUTED),34);
        LinearLayout buttons=a.line(false);a.row(box,buttons,49);
        a.share(buttons,a.btn(owned?"Close":"Cancel",a::dismiss));
        if(owned){
            for(Chart song:local)if(!song.builtin&&song.id.equalsIgnoreCase(downloaded.get(c.id))){
                a.share(buttons,a.accent("Show in Single Play",()->{a.dismiss();tap(song);}));
                break;
            }
        }else a.share(buttons,a.accent("Download",()->work("Downloading "+c.name+"…",()->{
            try(Shelf.Batch tx=shelf.new Batch()){
                tx.item(c,shelf::fetch,false);
                Shelf.Result result=tx.commit();
                complete(result,tx.owned);
            }
        })));
        a.sheet(box,425,215,true);
    }
    void files(){
        LinearLayout box=a.line(true);a.row(box,a.btn("Import ZIP",this::pick),44);
        a.row(box,a.btn("Full repository ZIP",()->picker(true)),44);
        a.row(box,a.btn("Scan & Fix",this::scan),44);
        a.row(box,a.btn("Export songs",()->{a.dismiss();save();selecting=true;build();}),44);
        a.row(box,a.btn("Close",a::dismiss),44);a.sheet(box,305,274,true);
    }
    void pick(){picker(false);}
    void picker(boolean whole){
        a.dismiss();hideKeyboard();
        Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,!whole);
        try{a.startActivityForResult(i,whole?3603:3601);}catch(ActivityNotFoundException x){a.toast("No document picker available");}
    }
    void scan(){a.dismiss();prompt(null);}
    void prompt(List<Uri> items){
        LinearLayout box=a.line(true);
        a.row(box,a.label(items==null?"Scan & Fix":"Import ZIP",18,MINT),31);
        a.row(box,a.label(items==null?"Find songs in files/Explode and repair known missing levels. Originals are kept.":
            items.size()+" archive(s)  ·  Up to 100 songs, 160 MB total and 240 MB unpacked.",14,LIGHT),50);
        CheckBox option=a.style(new CheckBox(a),"Use black artwork or silence for missing files",13,MUTED);
        a.row(box,option,47);
        LinearLayout buttons=a.line(false);a.row(box,buttons,48);
        a.share(buttons,a.btn("Cancel",a::dismiss));
        a.share(buttons,a.accent(items==null?"Scan":"Import",()->{
            boolean allow=option.isChecked();
            work("Checking files…",()->complete(new Packs(shelf,allow,this::progress).run(items)));
        }));a.sheet(box,440,226,true);
    }
    void complete(Shelf.Result r){complete(r,null);}
    void complete(Shelf.Result r,Map<String,String> storeIds){
        done(()->{
            if(storeIds!=null&&open&&store){
                downloaded=storeIds;
                ((BaseAdapter)grid.getAdapter()).notifyDataSetChanged();
            }
            pendingResult=r;snapshot=false;
            if(r.added+r.repaired==0){finishRefresh(true);return;}
            if(a.state!=1){finishRefresh(false);return;}
            refreshLibrary();
        });
    }
    Shelf.Result pendingResult;
    final Runnable reload=()->load(false,()->finishRefresh(true));
    final Runnable timeout=()->finishRefresh(false);
    void background(){
        // A Unity request can be dropped while the activity is paused.
        request++;opening=false;
        a.ui.removeCallbacks(reload);a.ui.removeCallbacks(timeout);
    }
    void foreground(){if(pendingResult!=null)refreshLibrary();}
    void refreshLibrary(){
        if(!a.running||pendingResult==null)return;
        if(a.state!=1){finishRefresh(false);return;}
        busy=true;
        a.sheet(a.label("Updating the song list…",15,LIGHT),410,82,true);
        int ticket=++request;
        a.ui.postDelayed(timeout,8000);
        if(!a.job(()->{
            float[] f=new float[16];int state=EZActivity.pulse(5,0,f);
            a.ui.post(()->{
                if(ticket!=request||!a.running)return;
                if(state!=1||a.state!=1){finishRefresh(false);return;}
                a.render(state,f);a.ui.postDelayed(reload,380);
            });
        }))finishRefresh(false);
    }
    void finishRefresh(boolean ok){
        Shelf.Result r=pendingResult;if(r==null)return;
        pendingResult=null;busy=false;background();
        if(a.state!=1){a.toast("Library checked. Reopen Single Play.");return;}
        if(ok&&(r.added>0||r.repaired>0)){
            if(open&&!store){save();build();}
            for(Chart c:local)if(c.music.equals(r.first)){
                a.dispatch(2,c.index,new float[16],(s,f)->{
                    if(grid!=null&&!store)((BaseAdapter)grid.getAdapter()).notifyDataSetChanged();
                    a.ui.postDelayed(()->a.send(4,0,0),310);
                });break;
            }
        }
        message("Song library",r.added+" added  ·  "+r.skipped+" already here  ·  "+r.broken+" skipped"+
            (r.repaired>0?"\n"+r.repaired+" levels repaired":"")+
            (r.substituted>0?"\n"+r.substituted+" with placeholders":"")+
            (r.reason!=null?"\n"+r.reason:r.added+r.skipped+r.repaired==0?"\nNo charts were found.":"")+
            (ok?"":"\nReopen Single Play to refresh."));
    }
    void export(){
        if(selected.isEmpty()){a.toast("Select songs to export first");return;}
        Set<String> ids=new LinkedHashSet<>(selected);
        LinearLayout box=a.line(true),buttons=a.line(false);
        a.row(box,a.label("Export "+ids.size()+(ids.size()==1?" song":" songs"),18,MINT),34);
        a.row(box,a.label("Includes music, artwork and charts. Scores and settings stay on this device.",14,LIGHT),54);
        CheckBox notes=a.style(new CheckBox(a),"Include song notes (may contain private text)",13,MUTED);
        a.row(box,notes,44);a.row(box,buttons,48);
        a.share(buttons,a.btn("Cancel",a::dismiss));
        a.share(buttons,a.accent("Save ZIP",()->saveZip(ids,notes.isChecked())));
        a.sheet(box,455,226,true);
    }
    void saveZip(Set<String> ids,boolean notes){
        work("Packing "+ids.size()+" songs…",()->{
            File f=shelf.export(ids,notes);
            done(()->{
                export=f;
                Intent create=new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
                        .setType("application/zip").putExtra(Intent.EXTRA_TITLE,"Dynamite-EZ.zip");
                try{a.startActivityForResult(create,3602);}
                catch(ActivityNotFoundException e){export=null;f.delete();a.toast("No document picker available");}
            });
        });
    }
    void result(int request,int code,Intent data){
        if(request==3603&&code==Activity.RESULT_OK&&data!=null&&data.getData()!=null&&"content".equals(data.getData().getScheme())){
            LinearLayout box=a.line(true);
            a.row(box,a.label("Full repository ZIP",18,MINT),39);
            a.row(box,a.label("Only the complete EDTA-gif archive matching the catalog is supported. Allow 18 GB free. Keep EZ open until the import finishes.",14,LIGHT),101);
            LinearLayout buttons=a.line(false);a.row(box,buttons,48);
            a.share(buttons,a.btn("Cancel",a::dismiss));
            a.share(buttons,a.accent("Import",()->work("Copying the archive…",()->complete(new Packs(shelf,false,this::progress).repository(data.getData())))));
            a.sheet(box,420,228,true);
        }
        if(request==3601&&code==Activity.RESULT_OK&&data!=null){
            List<Uri> items=new ArrayList<>();
            if(data.getClipData()!=null){
                ClipData clips=data.getClipData();
                for(int i=0;i<clips.getItemCount();i++)items.add(clips.getItemAt(i).getUri());
            }else if(data.getData()!=null)items.add(data.getData());
            if(items.size()>100){a.toast("Select up to 100 ZIP files");return;}
            for(Uri u:items)if(u==null||!"content".equals(u.getScheme())){a.toast("Choose ZIP files in Files");return;}
            if(!items.isEmpty())prompt(items);
        }
        if(request==3602&&export!=null){
            File f=export;export=null;
            if(code!=Activity.RESULT_OK||data==null||data.getData()==null||!"content".equals(data.getData().getScheme())){f.delete();return;}
            work("Saving ZIP…",()->{
                try(InputStream in=new FileInputStream(f);OutputStream out=a.getContentResolver().openOutputStream(data.getData(),"wt")){
                    require(out!=null,"Cannot write to that location");copy(in,out,160000000);
                }finally{f.delete();}
                done(()->{if(selecting)back();a.toast("ZIP saved");});
            });
        }
    }
    void dispose(){background();a.ui.removeCallbacks(requestCovers);a.ui.removeCallbacks(updateProgress);generation++;art.shutdownNow();if(export!=null)export.delete();}
}
