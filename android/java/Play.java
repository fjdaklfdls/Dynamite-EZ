package org.dynamiteez.android;

import android.graphics.*;
import android.media.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicReference;
import android.util.Log;
import static org.dynamiteez.android.EZActivity.*;

final class Play {
    final EZActivity a;
    int last,level;
    boolean cost,custom,first;
    volatile boolean pending;
    volatile int seekTicket;
    final boolean[] dynamix=new boolean[2];
    int selectedTier;
    volatile boolean repeat,background;
    volatile boolean audioLive,ended;
    volatile MediaPlayer player;
    File audio;
    float rate=1,flow=1,window=1,duration,base=1;
    float[] practice={1,1,1},full={1,1,1};
    float cursor,start,end;
    String song;
    FrameLayout overlay;
    LinearLayout card,buttons;
    Button practiceJudge;
    TextView stamp;
    Track track;
    boolean auto;
    float[] result;
    Play(EZActivity a){this.a=a;}
    static String fmt(String pattern,Object... args){return String.format(Locale.US,pattern,args);}
    void render(int s,float[] f){
        if(s==1){level=(int)f[4];cost=f[5]>0;}
        boolean recovered=background&&s==2;
        if(s!=3)background=false;
        if(s==last&&!recovered)return;
        a.ui.removeCallbacks(idle);
        if(s==2||s==4)a.ui.postDelayed(idle,850);
        int old=last;last=s;a.playing=s==3;
        if(overlay!=null){a.root.removeView(overlay);overlay=null;}
        if(s==1||s==0){
            if(old>=2){if(old==6)a.toast("Chart did not start");dispose();}
            return;
        }
        if(s==6){if(old==7){first=true;ended=false;start=0;end=duration;}return;}
        if(s==3)return;
        stopAudio();
        if(s==2){
            cursor=Math.min(duration,f[0]);base=f[1];auto=f[2]>0;
            if(first&&custom){first=false;resume(0);return;}
            first=false;paused();
        }else if(s==7)resultStrip();
        else if(s==4){result=f.clone();results();}
        else if(s==5){
            LinearLayout box=a.line(true);
            a.row(box,a.label("Playback stopped",18,MINT),38);
            a.row(box,a.label("This chart could not continue in this mode.",14,LIGHT),49);
            a.row(box,a.btn("Back to songs",this::leave),46);a.sheet(box,400,183,true);
        }
    }
    void resize(){if(last==2&&overlay!=null)paused();else if(last==4&&result!=null)results();else if(last==7)resultStrip();}
    // Reconcile on the Unity queue before accepting another clock sample.
    // An interrupted seek may have advanced native state without a UI reply.
    boolean needsPause(){return background||a.playing&&!audioLive&&!pending;}
    void clock(float[] f){
        f[0]=-1;
        MediaPlayer p=player;
        if(p==null||!audioLive)return;
        try{
            f[0]=ended?duration:p.getCurrentPosition()*.001f;
            f[1]=ended?1:0;
            if(!custom&&(ended||f[0]>=end)&&!repeat){
                repeat=true;
                a.ui.post(()->{if(last==3&&repeat)resume(start);});
            }
        }catch(IllegalStateException ignored){a.ui.post(()->a.send(9,0,0));}
    }
    void background(){
        queuedPreview.set(null);
        if(last==3||pending){background=true;stopAudio();first=false;}
    }
    void stopAudio(){
        seekTicket++;audioLive=false;repeat=false;pending=false;
        MediaPlayer p=player;
        if(p!=null)try{p.setOnSeekCompleteListener(null);if(p.isPlaying())p.pause();}catch(IllegalStateException ignored){}
    }
    void dispose(){
        queuedPreview.set(null);
        a.ui.removeCallbacks(idle);
        stopAudio();MediaPlayer p=player;player=null;
        if(p!=null)p.release();if(audio!=null){audio.delete();audio=null;}
        ended=false;background=false;
    }
    void arm(){prepare(false);}
    void custom(){prepare(true);}
    void prepare(boolean custom){
        if(a.chosen<0){a.toast("Select a song first");return;}
        if(cost){a.toast("Set PP Cost to zero for an unscored round");return;}
        int id=a.chosen,difficulty=level;
        a.catalog.selectedRow(id,c->{
            if(level!=difficulty||a.chosen!=id||cost){a.toast("Check your selected chart");return;}
            song=c.name;
            selectedTier=0;
            if(difficulty>=0&&difficulty<c.grades.size()){
                String tier=c.grades.get(difficulty).split(",")[0];
                for(int i=1;i<Chart.TIERS.length;i++)if(tier.equals(Chart.TIERS[i]))selectedTier=i;
            }
            this.custom=custom;float[] v=custom?full:practice;rate=v[0];flow=v[1];window=v[2];
            if(!custom){open(c,difficulty);return;}
            LinearLayout box=a.line(true);
            a.row(box,a.label("Custom  ·  "+c.name,18,MINT),31);
            controls(box,false);
            LinearLayout rules=a.line(false);a.row(box,rules,41);
            a.share(rules,ruleButton());
            a.share(rules,a.label("Results are not saved.",13,MUTED));
            LinearLayout line=a.line(false);a.row(box,line,47);
            a.share(line,a.btn("Exit",a::dismiss));a.share(line,a.accent("Start",()->open(c,difficulty)));
            a.sheet(box,490,294,true);
        });
    }
    static byte[] resultArt(Shelf shelf,Chart c){
        Bitmap image=null;
        try{
            byte[] encoded=shelf.media(c,true);
            BitmapFactory.Options o=new BitmapFactory.Options();o.inJustDecodeBounds=true;
            BitmapFactory.decodeByteArray(encoded,0,encoded.length,o);
            if(o.outWidth>0&&o.outHeight>0&&(long)o.outWidth*o.outHeight<=64000000){
                o.inJustDecodeBounds=false;o.inSampleSize=1;
                while(Math.max(o.outHeight,o.outWidth)/o.inSampleSize>512)o.inSampleSize*=2;
                image=BitmapFactory.decodeByteArray(encoded,0,encoded.length,o);
            }
        }catch(Exception ignored){}
        if(image==null){image=Bitmap.createBitmap(32,18,Bitmap.Config.ARGB_8888);image.eraseColor(Color.BLACK);}
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        image.compress(Bitmap.CompressFormat.PNG,100,bytes);image.recycle();
        return bytes.toByteArray();
    }
    void open(Chart c,int difficulty){
        if(level!=difficulty||a.chosen!=c.index||cost){a.dismiss();a.toast("Check your song and settings first");return;}
        dispose();Shelf shelf=a.catalog.shelf;
        a.catalog.work("Preparing "+c.name+"…",()->{
            File temp=File.createTempFile("audio-",".mp3",shelf.cache);
            MediaPlayer p=new MediaPlayer();boolean good=false;
            try{
                Shelf.put(temp,shelf.media(c,false));
                byte[] backdrop=custom?resultArt(shelf,c):null;
                p.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
                p.setDataSource(temp.getAbsolutePath());p.prepare();int length=p.getDuration();
                Shelf.require(length>0&&length<86400000,"Unsupported music file");
                a.catalog.done(()->{
                    if(!a.running||a.state!=1||level!=difficulty||a.chosen!=c.index||cost){p.release();temp.delete();return;}
                    duration=end=length*.001f;start=cursor=0;first=true;audio=temp;player=p;
                    p.setOnCompletionListener(mp->{if(mp==player&&audioLive)ended=true;});
                    p.setOnErrorListener((mp,w,e)->{if(mp==player){stopAudio();a.send(9,0,0);a.toast("Audio interrupted");}return true;});
                    float[] f=params(duration);f[4]=difficulty;f[5]=custom?1:0;
                    a.job(()->{
                        EZActivity.stageResultArt(backdrop);
                        int state=EZActivity.pulse(6,c.index,f);
                        a.ui.post(()->{
                            if(state!=6){dispose();a.toast("Could not start. Check your selection and PP setting.");}
                            else if(a.running&&last<2)a.render(state,f);
                        });
                    });
                });
                good=true;
            }finally{if(!good){temp.delete();p.release();}}
        });
    }
    String rule(){return dynamix[custom?1:0]?"Dynamix":"Dynamite";}
    Button ruleButton(){
        Button b=a.btn("",()->{});
        Runnable redraw=()->{
            b.setText("Judge   "+rule()+"  ⇄");
            b.setTextColor(dynamix[custom?1:0]?MINT:LIGHT);
            b.setContentDescription("Judgment timing: "+rule()+". Tap to switch.");
        };
        b.setOnClickListener(v->{
            if(pending)return;
            int i=custom?1:0;dynamix[i]=!dynamix[i];
            redraw.run();
        });
        redraw.run();
        if(!android.os.Process.is64Bit()){b.setEnabled(false);b.setText("Judge   Dynamite");}
        return b;
    }
    float[] params(float t){
        float[] f=new float[16];f[0]=t;f[1]=rate;f[2]=flow;f[3]=window;
        f[8]=dynamix[custom?1:0]?1:0;f[9]=selectedTier;return f;
    }
    void leave(){queuedPreview.set(null);a.ui.removeCallbacks(idle);stopAudio();a.send(10,0,0);}
    void resume(float t){resume(t,false);}
    void resume(float t,boolean forceReset){
        MediaPlayer p=player;
        if(p==null||pending||background||!a.running)return;
        queuedPreview.set(null);
        a.ui.removeCallbacks(idle);
        stopAudio();pending=true;ended=false;background=false;
        int ticket=seekTicket;
        float from=t<start||t>=end?start:t;
        p.setOnSeekCompleteListener(mp->{
            if(ticket!=seekTicket||!a.running||mp!=player||!pending||last!=2&&last!=3&&last!=4)return;
            mp.setOnSeekCompleteListener(null);
            float[] values=params(from);values[10]=forceReset?1:0;
            if(!a.job(()->{
                if(!a.running||ticket!=seekTicket)return;
                int s=pulse(7,0,values);
                a.ui.post(()->{
                    if(ticket!=seekTicket||!a.running||player!=mp)return;
                    if(s<0){pending=false;background=true;a.toast("Could not resume. Try again.");return;}
                    a.render(s,values);
                    if(s!=3){pending=false;return;}
                    try{
                        mp.setPlaybackParams(new PlaybackParams().allowDefaults().setPitch(1).setSpeed(rate));
                        mp.start();audioLive=true;repeat=false;
                    }catch(Exception ex){background=true;a.toast("This device could not play that speed");}
                    finally{pending=false;}
                });
            })){pending=false;background=true;}
        });
        try{p.seekTo(Math.round(from*1000),MediaPlayer.SEEK_CLOSEST);}
        catch(IllegalStateException ex){pending=false;a.toast("Cannot seek in this file");}
    }
    void control(LinearLayout panel,int index,String name,int low,int high,boolean live){
        LinearLayout row=a.line(false);a.row(panel,row,live?35:40);
        TextView title=a.label("",13,LIGHT);a.cell(row,title,a.dp(108),-1,0);
        SeekBar slider=new SeekBar(a);
        slider.setMax(high-low);slider.setProgress(Math.round(20*(index==0?rate:index==1?flow:window))-low);
        slider.setThumbTintList(android.content.res.ColorStateList.valueOf(MINT));
        slider.setProgressTintList(android.content.res.ColorStateList.valueOf(MINT));
        Runnable update=()->{
            float value=(low+slider.getProgress())/20f;
            if(index==0)rate=value;else if(index==1)flow=value;else window=value;
            (custom?full:practice)[index]=value;
            title.setText(name+(index==2?fmt("  %.0f%%",value*100):fmt("  %.2f×",value)));
        };
        a.cell(row,a.btn("−",()->slider.setProgress(slider.getProgress()-1)),a.dp(34),-1,0);
        a.share(row,slider);
        a.cell(row,a.btn("+",()->slider.setProgress(slider.getProgress()+1)),a.dp(34),-1,0);
        slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar s,int v,boolean user){update.run();}
            public void onStartTrackingTouch(SeekBar s){}
            public void onStopTrackingTouch(SeekBar s){}
        });
        update.run();
    }
    void controls(LinearLayout box,boolean live){
        control(box,0,"Song",10,40,live);control(box,1,"Scroll",10,60,live);control(box,2,"Window",10,40,live);
    }
    void resultStrip(){
        if(overlay!=null)a.root.removeView(overlay);
        overlay=new FrameLayout(a);a.root.addView(overlay,new FrameLayout.LayoutParams(-1,-1));
        int h=a.root.getHeight()-a.top;
        int gh=Math.min(h,Math.round(a.width*9f/16));
        int width=Math.min(a.width-a.dp(14),Math.round(gh*1.5f));
        TextView strip=a.label(fmt("CUSTOM   ·   Song %.2f×   ·   Scroll %.2f×   ·   %s   ·   Window %.0f%%   ·   Results are not saved.",rate,flow,rule(),window*100),13,MINT);
        strip.setSingleLine(true);strip.setTypeface(Typeface.DEFAULT_BOLD);
        strip.setAutoSizeTextTypeUniformWithConfiguration(a.dp(8),a.dp(14),1,0);
        strip.setBackground(a.box(0xe509121f,0xb963edcf,9));
        a.place(overlay,strip,a.left+(a.width-width)/2,a.top+(h-gh)/2+Math.round(gh*.112f),width,Math.round(gh*.05f));
    }
    void results(){
        LinearLayout box=a.line(true);
        a.row(box,a.label("CUSTOM   ·   "+song+(auto?"   ·   AUTO":""),18,MINT),36);
        a.row(box,a.label(fmt("Song %.2f×    Scroll %.2f×    %s    Window %.0f%%",rate,flow,rule(),window*100),14,LIGHT),28);
        String score=result[7]>=0&&result[7]<=1000000?fmt("%07d",(int)result[7]):"Finished";
        a.row(box,a.label(score,36,LIGHT),54);
        a.row(box,a.label(fmt("Perfect  %d     Good  %d     Miss  %d     Max combo  %d",(int)result[3],(int)result[4],(int)result[5],(int)result[6]),14,LIGHT),36);
        a.row(box,a.label("Results are not saved.",14,MINT),25);
        LinearLayout row=a.line(false);a.row(box,row,45);
        a.share(row,a.btn("Back to songs",this::leave));a.share(row,a.accent("Retry",()->resume(0)));
        a.sheet(box,520,285,true);
    }
    void paused(){
        if(overlay!=null)a.root.removeView(overlay);
        if(custom){
            LinearLayout body=a.line(true);
            a.row(body,a.label("Custom paused",19,LIGHT),42);
            a.row(body,a.label(fmt("Song %.2f×    Scroll %.2f×    %s    Window %.0f%%",rate,flow,rule(),window*100),14,MUTED),34);
            LinearLayout row=a.line(false);a.row(body,row,48);
            a.share(row,a.btn("Exit",this::leave));a.share(row,a.btn("Retry",()->resume(0)));a.share(row,a.accent("Continue",()->resume(cursor)));
            a.sheet(body,455,175,true);return;
        }
        overlay=new FrameLayout(a);overlay.setClickable(true);
        a.root.addView(overlay,new FrameLayout.LayoutParams(-1,-1));
        int x=a.left,y=a.top,w=a.width,h=a.height;
        card=a.line(true);card.setBackground(a.box(DARK,0xff506481,14));controls(card,true);
        int cw=Math.min(a.dp(380),Math.max(a.dp(292),w/2-a.dp(27)));
        if(cw>w/2-a.dp(15))cw=Math.min(cw,w-a.dp(166));
        a.place(overlay,card,x+w-cw-a.dp(10),y+a.dp(5),cw,a.dp(132));
        // Keep the original central play icon usable even with the overlay open.
        if(cw<=w/2-a.dp(20)){
            View playIcon=new View(a);playIcon.setContentDescription("Resume");
            playIcon.setOnClickListener(v->resume(cursor));
            a.place(overlay,playIcon,x+w/2-a.dp(27),y+Math.round(h*.12f)-a.dp(27),a.dp(54),a.dp(54));
        }
        stamp=a.label("",14,LIGHT);stamp.setBackground(a.box(DARK,0x997b95b4,10));
        int timerY=y+Math.max(a.dp(8),a.fpsLayout==null?0:a.fpsLayout.timerInset()+a.dp(3));
        a.place(overlay,stamp,x+a.dp(8),timerY,Math.min(a.dp(240),w-cw-a.dp(25)),a.dp(55));
        practiceJudge=ruleButton();
        a.place(overlay,practiceJudge,x+a.dp(8),timerY+a.dp(61),Math.min(a.dp(210),w-cw-a.dp(25)),a.dp(40));
        int tw=Math.min(a.dp(690),w-a.dp(50));
        track=new Track();
        int mid=Math.max(a.dp(136),(h-a.dp(99))/2+a.dp(16));
        mid=Math.min(h-a.dp(145),mid);
        a.place(overlay,track,x+(w-tw)/2,y+mid,tw,a.dp(99));
        buttons=a.line(false);
        a.share(buttons,a.btn("Exit",this::leave));
        a.share(buttons,a.btn("Clear A–B",()->{start=0;end=duration;update();}));
        a.share(buttons,a.btn("−5 s",()->jump(cursor-5)));
        a.share(buttons,a.btn("+5 s",()->jump(cursor+5)));
        a.share(buttons,a.btn("Restart A",()->resume(start,true)));
        a.share(buttons,a.accent("Resume",()->resume(cursor)));
        int bw=Math.min(a.dp(668),w-a.dp(12));a.place(overlay,buttons,x+(w-bw)/2,y+h-a.dp(52),bw,a.dp(48));
        update();
    }
    void update(){
        stamp.setText(time(cursor)+"  /  "+time(duration)+"\nA  "+time(start)+"     B  "+time(end));
        track.invalidate();
    }
    static String time(float sec){
        int cs=(int)(sec*100),s=cs/100%60,f=cs%100;
        return (cs/6000)+":"+(s<10?"0":"")+s+"."+(f<10?"0":"")+f;
    }
    // Unity can idle once the practice preview is still. The controls live
    // on Android's UI thread and remain interactive at display speed.
    final Runnable idle=this::idleIfStill;
    void idleIfStill(){
        if(a.running&&(last==2||last==4)&&!pending&&!audioLive)a.coverPlayer(true);
    }
    void touchPreview(){
        a.ui.removeCallbacks(idle);
        a.ui.postDelayed(idle,850);
    }
    // A fast touch display can outpace Unity while it rebuilds a section.
    // Keep only the newest seek in the player queue. Every request includes
    // the absolute position and all three controls, so no delta is lost.
    final AtomicReference<float[]> queuedPreview=new AtomicReference<>();
    void showPreview(){
        float[] f=queuedPreview.getAndSet(null);
        if(f==null||!a.running||a.state!=2)return;
        int result=pulse(8,0,f);
        if(result!=2)a.ui.post(()->{
            if(!a.running||a.state!=2)return;
            if(result<0)a.toast("Preview unavailable");else a.render(result,f);
        });
    }
    boolean previewPending;
    void jump(float t){
        cursor=Math.min(duration,Math.max(0,t));
        if(previewPending)return;
        previewPending=true;
        a.root.postOnAnimation(()->{
            previewPending=false;
            if(last!=2||pending||!a.running)return;
            update();touchPreview();
            if(queuedPreview.getAndSet(params(cursor))==null&&!a.job(this::showPreview))queuedPreview.set(null);
        });
    }
    final class Track extends View {
        final Paint p=new Paint(1);
        int which;float grab;
        Track(){super(a);setContentDescription("Loop start, position and loop end");}
        float edge(){return a.dp(19);}
        float pos(float t){return edge()+(getWidth()-2*edge())*t/duration;}
        void mark(Canvas c,float t,int color,int row,String label){
            float x=pos(t),y=getHeight()*.5f,cy=y+a.dp(31)*row;
            p.setColor(0xeb081122);p.setStrokeWidth(a.dp(6));c.drawLine(x,cy,x,y,p);
            c.drawCircle(x,cy,a.dp(14),p);p.setColor(color);p.setStrokeWidth(a.dp(3));
            c.drawLine(x,cy,x,y,p);c.drawCircle(x,cy,a.dp(12),p);
            p.setColor(Color.WHITE);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(a.dp(13));p.setFakeBoldText(true);
            c.drawText(label,x,cy+a.dp(4),p);
        }
        protected void onDraw(Canvas c){
            float y=getHeight()/2f;
            p.setColor(0xdc122035);c.drawRoundRect(edge()-4,y-a.dp(11),getWidth()-edge()+4,y+a.dp(11),7,7,p);
            p.setColor(0x909eb3cd);c.drawRect(edge(),y-a.dp(6),getWidth()-edge(),y+a.dp(6),p);
            p.setColor(0xdfffffff);c.drawRect(pos(start),y-a.dp(6),pos(end),y+a.dp(6),p);
            mark(c,start,0xff127cff,-1,"A");mark(c,end,0xffee4148,1,"B");mark(c,cursor,0xff0ecc75,0,"");
        }
        public boolean onTouchEvent(MotionEvent e){
            float x=e.getX(),y=e.getY()-getHeight()/2f;
            switch(e.getActionMasked()){
            case MotionEvent.ACTION_DOWN:
                which=y< -a.dp(16)?-1:y>a.dp(16)?1:0;
                grab=x-pos(which<0?start:which>0?end:cursor);
                if(Math.abs(grab)>a.dp(25)){if(which!=0)return false;grab=0;}
                practiceJudge.setVisibility(INVISIBLE);card.setVisibility(INVISIBLE);buttons.setVisibility(INVISIBLE);break;
            case MotionEvent.ACTION_UP:case MotionEvent.ACTION_CANCEL:
                practiceJudge.setVisibility(VISIBLE);card.setVisibility(VISIBLE);buttons.setVisibility(VISIBLE);if(e.getAction()==3)return true;break;
            case MotionEvent.ACTION_MOVE:break;
            default:return true;
            }
            float t=Math.max(0,Math.min(duration,(x-grab-edge())*duration/(getWidth()-2*edge())));
            float gap=Math.min(.5f,duration);
            if(which<0)start=Math.min(end-gap,t);else if(which>0)end=Math.max(start+gap,t);else {jump(t);return true;}
            update();return true;
        }
    }
}
