package org.dynamiteez.android;

import android.app.*;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.os.*;
import android.util.Log;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.lang.reflect.Method;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

public final class EZActivity extends com.unity3d.player.UnityPlayerActivity {
    static final String TAG="DynamiteEZ";
    static final int MINT=0xff63edcf, LIGHT=0xfff5f8ff, DARK=0xf4111b2b, MUTED=0xffb9c8df;
    static native void stageResultArt(byte[] b);
    static native int pulse(int event,int arg,float[] state);
    static native String[][] readRows(int index,boolean reuse);
    static native void covered(boolean value);
    void coverPlayer(boolean value){job(()->covered(value));}
    static native byte[] convert(byte[] data,boolean encode);
    final Handler ui=new Handler(Looper.getMainLooper());
    final ExecutorService worker=Executors.newSingleThreadExecutor();
    final AtomicBoolean posted=new AtomicBoolean();
    volatile boolean running,playing;
    Method queue;
    Object player;
    FrameLayout root,bar,panel;
    float density;
    int left,top,width,height;
    Button level,practice;
    volatile int state;
    int chosen=-1;
    long lastSort;
    boolean ordering;
    Rail rail;
    Catalog catalog;
    Play play;
    FrameRate refresh;
    TextView fpsLabel;
    View gameView;
    FpsLayout fpsLayout;
    int gameMargin;
    volatile boolean showFps;
    int lastFps=-1;
    String fpsText(){return (lastFps<0?"–":String.valueOf(lastFps))+(fpsLayout.stacked?"\nFPS":" FPS");}
    void placeFps(){
        if(fpsLabel!=null){root.removeView(fpsLabel);fpsLabel=null;}
        if(!showFps||fpsLayout==null)return;
        FpsLayout p=fpsLayout;
        fpsLabel=label(fpsText(),12,MINT);
        fpsLabel.setTypeface(Typeface.DEFAULT_BOLD);
        fpsLabel.setPadding(0,0,0,0);
        fpsLabel.setLines(p.stacked?2:1);
        fpsLabel.setAutoSizeTextTypeUniformWithConfiguration(Math.max(1,dp(7)),dp(12),1,0);
        fpsLabel.setBackground(box(0xd4081120,0,4));
        fpsLabel.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        place(root,fpsLabel,left+p.x,top-p.reserve+p.y,p.width,p.height);
        if(panel!=null)panel.bringToFront();
    }
    void toggleFps(){
        showFps=!showFps;lastFps=-1;
        getSharedPreferences("ez_display",MODE_PRIVATE).edit().putBoolean("showFps",showFps).apply();
        layout();
    }
    void updateFps(int fps){
        if(fpsLabel==null||!showFps)return;
        if(fps!=lastFps){lastFps=fps;fpsLabel.setText(fpsText());}
        if(panel==null&&root.getChildAt(root.getChildCount()-1)!=fpsLabel)fpsLabel.bringToFront();
    }
    interface Reply {void done(int state,float[] fields);}
    long earliestProbe;
    protected void onCreate(Bundle saved){
        earliestProbe=SystemClock.uptimeMillis()+3500;
        try {
            if(StartupConfig.recover(getExternalFilesDir(null)))
                Log.i(TAG,"Set aside an empty game config for regeneration");
        }catch(IOException|SecurityException ex){
            Log.w(TAG,"Could not check the game config",ex);
        }
        super.onCreate(saved);

        try{
            System.loadLibrary("ez");
            java.lang.reflect.Field field=com.unity3d.player.UnityPlayerActivity.class.getDeclaredField("mUnityPlayer");
            field.setAccessible(true);player=field.get(this);
            if(player==null)return;
            try{queue=player.getClass().getMethod("invokeOnMainThread",Runnable.class);}
            catch(NoSuchMethodException legacy){
                queue=player.getClass().getDeclaredMethod("queueGLThreadEvent",Runnable.class);
                queue.setAccessible(true);
            }
        }catch(ReflectiveOperationException|LinkageError ex){Log.e(TAG,"Cannot load EZ",ex);return;}
        refresh=new FrameRate(this);
        showFps=getSharedPreferences("ez_display",MODE_PRIVATE).getBoolean("showFps",false);
        ViewGroup content=findViewById(android.R.id.content);
        if(content!=null&&content.getChildCount()>0){
            gameView=content.getChildAt(0);
            if(gameView.getLayoutParams() instanceof ViewGroup.MarginLayoutParams)
                gameMargin=((ViewGroup.MarginLayoutParams)gameView.getLayoutParams()).topMargin;
        }
        root=new FrameLayout(this);
        root.setMotionEventSplittingEnabled(false);
        addContentView(root,new ViewGroup.LayoutParams(-1,-1));
        catalog=new Catalog(this);play=new Play(this);
        root.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob)->layout());
        root.setOnApplyWindowInsetsListener((v,i)->{v.post(this::layout);return i;});
        root.post(this::layout);
    }
    void layout(){
        if(root.getWidth()<1||root.getHeight()<1)return;
        WindowInsets wi=root.getRootWindowInsets();
        int x=0,y=0,r=0,b=0;
        if(wi!=null){
            int[] origin=new int[2];root.getLocationInWindow(origin);
            y=Math.max(0,wi.getSystemWindowInsetTop()-origin[1]);
            if(Build.VERSION.SDK_INT>=28&&wi.getDisplayCutout()!=null){
                DisplayCutout c=wi.getDisplayCutout();x=c.getSafeInsetLeft();y=Math.max(y,c.getSafeInsetTop()-origin[1]);r=c.getSafeInsetRight();b=c.getSafeInsetBottom();
            }
            if(Build.VERSION.SDK_INT>=29)b=Math.max(b,wi.getMandatorySystemGestureInsets().bottom);
        }
        if(wi!=null&&Build.VERSION.SDK_INT>=30){
            android.graphics.Insets bars=wi.getInsets(WindowInsets.Type.statusBars()|WindowInsets.Type.navigationBars());
            int[] origin=new int[2];root.getLocationInWindow(origin);
            y=Math.max(y,bars.top-origin[1]);x=Math.max(x,bars.left-origin[0]);r=Math.max(r,bars.right);
        }
        int w=root.getWidth()-x-r,h=root.getHeight()-y-b;
        int oldReserve=fpsLayout==null?0:fpsLayout.reserve;
        if(width==w&&height+oldReserve==h&&left==x&&top-oldReserve==y&&showFps==(fpsLayout!=null))return;
        float scale=Math.min(getResources().getDisplayMetrics().density,Math.min(w/560f,h/305f));
        if(scale<=0)return;
        fpsLayout=showFps?new FpsLayout(w,root.getHeight()-y,scale):null;
        int reserve=fpsLayout==null?0:fpsLayout.reserve;
        // Only near 16:9 is there no unused border. In that case give the
        // game and the EZ controls the same inset so taps stay aligned.
        if(gameView!=null&&gameView.getLayoutParams() instanceof ViewGroup.MarginLayoutParams){
            ViewGroup.MarginLayoutParams params=(ViewGroup.MarginLayoutParams)gameView.getLayoutParams();
            if(params.topMargin!=gameMargin+reserve){
                params.topMargin=gameMargin+reserve;
                gameView.setLayoutParams(params);
            }
        }
        y+=reserve;h-=reserve;
        width=w;height=h;left=x;top=y;
        density=Math.min(getResources().getDisplayMetrics().density,Math.min(w/560f,h/305f));
        if(density<=0)return;
        if(bar!=null)root.removeView(bar);
        bar=new FrameLayout(this);root.addView(bar,0,new FrameLayout.LayoutParams(-1,-1));
        makeBar();bar.setVisibility(state==1?View.VISIBLE:View.GONE);
        if(catalog.open)catalog.resize();
        if(frameLabel!=null)more();
        if(panel!=null)panel.bringToFront();
        if(play!=null)play.resize();
        placeFps();
    }
    int dp(float v){return Math.round(density*v);}
    int w(){return Math.round(width/density);}
    int h(){return Math.round(height/density);}
    void place(FrameLayout parent,View v,int x,int y,int w,int h){
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(w,h);
        lp.leftMargin=x;lp.topMargin=y;parent.addView(v,lp);
    }
    GradientDrawable box(int color,int line,float radius){
        GradientDrawable bg=new GradientDrawable();
        bg.setColor(color);bg.setCornerRadius(dp(radius));
        if(line!=0)bg.setStroke(Math.max(1,dp(1)),line);
        return bg;
    }
    <T extends TextView>T style(T v,String text,float size,int color){
        v.setText(text);v.setTextColor(color);v.setGravity(Gravity.CENTER);
        v.setTextSize(0,dp(size));v.setIncludeFontPadding(false);
        v.setMinimumHeight(0);v.setMinimumWidth(0);v.setMinWidth(0);v.setMinHeight(0);
        v.setAllCaps(false);v.setPadding(dp(4),0,dp(4),0);
        return v;
    }
    TextView label(String s,float size,int color){return style(new TextView(this),s,size,color);}
    Button btn(String text,Runnable f){
        Button b=style(new Button(this),text,14,LIGHT);
        b.setTypeface(Typeface.DEFAULT_BOLD);b.setSingleLine(true);
        b.setAutoSizeTextTypeUniformWithConfiguration(dp(10),dp(15),1,0);
        b.setBackground(new RippleDrawable(android.content.res.ColorStateList.valueOf(0x557bf9db),
                box(0xf0152134,0xaecddcec,13),null));
        b.setStateListAnimator(null);
        b.setOnClickListener(v->f.run());return b;
    }
    Button accent(String text,Runnable f){
        Button b=btn(text,f);b.setBackground(box(MINT,0,12));b.setTextColor(DARK);return b;
    }
    LinearLayout line(boolean vertical){
        LinearLayout l=new LinearLayout(this);l.setOrientation(vertical?1:0);l.setGravity(Gravity.CENTER);return l;
    }
    void cell(LinearLayout line,View v,int width,int height,float weight){
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(width,height,weight);
        int m=dp(3);p.setMargins(m,m,m,m);line.addView(v,p);
    }
    void row(LinearLayout line,View v,int units){cell(line,v,-1,dp(units),0);}
    void share(LinearLayout line,View v){cell(line,v,0,-1,1);}
    void makeBar(){
        int gw=Math.min(width,Math.round(height*16f/9)),gx=left+(width-gw)/2,gy=top+(height-Math.round(gw*9f/16))/2;
        // Unity renders under the bottom gesture inset. Only the new
        // controls need to avoid it. Match the original order button's canvas.
        int viewHeight=root.getHeight()-top;
        int vw=Math.min(width,Math.round(viewHeight*16f/9));
        int vx=left+(width-vw)/2,vy=top+(viewHeight-Math.round(vw*9f/16))/2;
        View orderArea=new View(this);orderArea.setContentDescription("Change song order");
        orderArea.setOnClickListener(v->nextOrder());
        place(bar,orderArea,vx+Math.round(.205f*vw),vy+Math.round(.453f*vw),Math.round(.197f*vw),Math.round(.044f*vw));
        int bx=gx+Math.round(.447f*gw),end=Math.min(gx+gw-dp(4),left+width-dp(4)),span=end-bx;
        int cy=gy+Math.round(.099f*gw),cx=gx+Math.round(.524f*gw);
        boolean shortRow=gw<dp(655)||span<dp(338),full=span>=dp(540);
        Button browse=btn("Browse",catalog::show),more=btn("More",this::more);
        level=btn("Level ↕",this::sort);practice=btn("Practice",()->play.arm());
        Button custom=btn("Custom",()->play.custom());
        int size=Math.min(dp(43),Math.round(gw*.046f));
        if(shortRow){
            int bw=Math.round(gw*.16f);
            place(bar,browse,cx-bw/2,cy-size/4,bw,size);
            place(bar,more,cx-bw/2,cy+size*3/4+dp(4),bw,size);
        }else{
            int gap=dp(4),pos=bx;
            Button[] bs=full?new Button[]{level,browse,custom,practice,btn("Import ZIP",catalog::pick),btn("Scan & Fix",catalog::scan),more}
                    :new Button[]{level,browse,custom,practice,more};
            int[] units=full?new int[]{14,14,14,16,16,16,10}:new int[]{19,19,19,27,16};
            for(int i=0;i<bs.length;i++){
                int section=(span-gap*(bs.length-1))*units[i]/100;
                place(bar,bs[i],pos,cy-size/2,section,size);pos+=section+gap;
            }
        }
        int start=shortRow?gy+(int)(gw*.337):cy+size/2+dp(9);
        int stop=gy+(int)(gw*(shortRow?.45:.485));
        rail=new Rail(this,f->send(3,0,f));
        if(stop-start>dp(44))place(bar,rail,cx-dp(21),start,dp(42),stop-start);
        refresh(prevOrder);
    }
    int prevOrder=-100;
    void refresh(int order){
        if(level==null)return;
        level.setText(order==1?"Level ↑":order==-1?"Level ↓":"Level ↕");
        practice.setText("Practice");practice.setTextColor(MINT);
    }
    void nextOrder(){
        long t=SystemClock.elapsedRealtime();
        if(ordering||t-lastSort<450)return;
        ordering=true;lastSort=t;
        job(()->{
            float[] f=new float[16];int s=pulse(11,0,f);
            ui.post(()->{
                ordering=false;
                if(s==1&&state==1&&running){
                    render(s,f);
                    ui.postDelayed(()->send(4,0,0),210);
                }
            });
        });
    }
    void sort(){long t=SystemClock.elapsedRealtime();if(ordering||t-lastSort<700)return;lastSort=t;dispatch(1,0,new float[16],(s,f)->ui.postDelayed(()->send(4,0,0),210));}
    TextView frameLabel,frameHint;
    void updateFrameLabel(){
        if(frameLabel==null)return;
        int limit=refresh.choice(),fps=refresh.target;
        frameLabel.setText("Target  "+fps+" fps");
        frameHint.setText(limit==FrameTarget.AUTO?"Auto picks the fastest supported rate up to 120 fps."
                :limit==fps?"Saved for all modes. Actual fps can vary."
                :"Using "+fps+" fps to match this display.");
    }
    Button action(String text,Runnable task){return btn(text,()->{dismiss();task.run();});}
    void more(){
        LinearLayout menu=line(true),head=line(false),rates=line(false),modes=line(false),files=line(false);
        TextView label=label("Frame rate",17,LIGHT),target=label("",14,MINT),hint=label("",12,MUTED);
        label.setTypeface(Typeface.DEFAULT_BOLD);label.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
        target.setGravity(Gravity.END|Gravity.CENTER_VERTICAL);
        share(head,label);share(head,target);
        row(menu,head,26);
        for(int fps:new int[]{FrameTarget.AUTO,60,90,120}){
            String title=fps==FrameTarget.AUTO?"Auto":String.valueOf(fps);
            Runnable choose=()->{if(refresh.choice()!=fps){refresh.select(fps);more();}};
            boolean selected=refresh.choice()==fps;
            Button option=selected?accent(title,choose):btn(title,choose);
            option.setSelected(selected);
            option.setContentDescription(fps==FrameTarget.AUTO?"Automatic frame rate":title+" fps");
            share(rates,option);
        }
        row(menu,rates,46);
        row(menu,hint,22);
        share(modes,action(level.getText().toString(),this::sort));
        share(modes,action("Custom",play::custom));
        share(modes,action("Practice",play::arm));
        row(menu,modes,47);
        share(files,action("Import ZIP",catalog::pick));
        share(files,action("Scan & Fix",catalog::scan));
        row(menu,files,47);
        LinearLayout bottom=line(false);
        share(bottom,showFps?accent("FPS counter  ON",this::toggleFps):btn("FPS counter  OFF",this::toggleFps));
        share(bottom,btn("Close",this::dismiss));
        row(menu,bottom,40);
        sheet(menu,398,280,true);
        frameLabel=target;frameHint=hint;updateFrameLabel();
    }
    void sheet(View content,int w,int h,boolean dim){
        dismiss();panel=new FrameLayout(this);panel.setClickable(dim);panel.setBackgroundColor(dim?0x97010712:0);
        root.addView(panel,new FrameLayout.LayoutParams(-1,-1));
        int dx=Math.min(dp(w),width-dp(12)),dy=Math.min(dp(h),height-dp(8));
        content.setBackground(box(DARK,0x887291b2,19));content.setPadding(dp(10),dp(6),dp(10),dp(6));
        place(panel,content,left+(width-dx)/2,top+(height-dy)/2,dx,dy);
    }
    void dismiss(){frameLabel=null;frameHint=null;if(panel!=null){root.removeView(panel);panel=null;}}
    void toast(String msg){Toast.makeText(this,msg,Toast.LENGTH_SHORT).show();}
    boolean job(Runnable work){
        if(!running||queue==null)return false;
        try{queue.invoke(player,work);return true;}
        catch(Exception x){Log.e(TAG,"Unity dispatch failed",x);posted.set(false);return false;}
    }
    // Player-thread storage. Take a snapshot only when Android needs to draw
    // changed UI. Ordinary gameplay has no per-frame Java message payload.
    final float[] frame=new float[16];
    final Runnable playerTick=()->{
        try{
            if(!running)return;
            frame[1]=0;
            boolean pause=play.needsPause();
            if(!pause)play.clock(frame);else frame[0]=-1;
            frame[14]=showFps?1:0;frame[15]=refresh.target;
            int result=pulse(pause?9:0,0,frame);
            if(!pause&&showFps&&frame[14]>=0){int measured=Math.round(frame[14]);ui.post(()->updateFps(measured));}
            if(pause||result!=state||result==1){
                float[] snapshot=frame.clone();
                ui.post(()->render(result,snapshot));
            }
        }finally{posted.set(false);}
    };
    final Runnable ticker=new Runnable(){public void run(){
        if(!running)return;
        if(posted.compareAndSet(false,true))job(playerTick);
        if(playing)root.postOnAnimation(this);else ui.postDelayed(this,state==6?40:state==1?130:250);
    }};
    void send(int event,int arg,float v){float[] f=new float[16];f[0]=v;dispatch(event,arg,f,null);}
    void dispatch(int event,int arg,float[] f,Reply r){
        job(()->{int result=pulse(event,arg,f);ui.post(()->{
            if(!running)return;
            if(result<0){toast("Could not complete action. Check the selected chart.");return;}
            render(result,f);if(r!=null)r.done(result,f);
        });});
    }
    void render(int s,float[] bus){
        if(!running||s<0)return;
        if(s!=state){
            Log.i(TAG,"Screen "+state+" -> "+s);state=s;
            if(bar!=null)bar.setVisibility(s==1?View.VISIBLE:View.GONE);
            if(s!=1){catalog.close();dismiss();}
        }
        if(s==1){
            if(rail!=null&&SystemClock.uptimeMillis()-rail.lastTouch>240)rail.display(bus[6]);
            chosen=(int)bus[0];int order=(int)bus[1];if(order!=prevOrder){prevOrder=order;refresh(order);}}
        play.render(s,bus);
    }
    @Override protected void onActivityResult(int request,int code,Intent data){
        super.onActivityResult(request,code,data);
        if(catalog!=null)ui.postDelayed(()->catalog.result(request,code,data),250);
    }
    @Override public void onBackPressed(){
        if(catalog!=null&&catalog.busy)return;
        if(panel!=null&&state==1){dismiss();return;}
        if(state>=2){if(state==3)send(9,0,0);else if(state==7)send(10,0,0);return;}
        if(catalog!=null&&catalog.open){catalog.back();return;}
        super.onBackPressed();
    }
    @Override public void onWindowFocusChanged(boolean focused){
        super.onWindowFocusChanged(focused);
        if(focused){getWindow().getDecorView().setSystemUiVisibility(5894);if(refresh!=null)refresh.refresh(true);}
    }
    @Override protected void onResume(){
        super.onResume();if(root==null)return;
        getWindow().getDecorView().setSystemUiVisibility(5894);
        refresh.resume();
        if(showFps){lastFps=-1;placeFps();}
        running=true;posted.set(false);if(catalog.open){coverPlayer(true);catalog.deferCovers();}
        catalog.foreground();
        ui.removeCallbacks(ticker);root.removeCallbacks(ticker);root.postDelayed(ticker,Math.max(400,earliestProbe-SystemClock.uptimeMillis()));
    }
    @Override protected void onPause(){
        if(catalog!=null&&catalog.open)coverPlayer(false);
        if(refresh!=null)refresh.stop();
        running=false;ordering=false;ui.removeCallbacks(ticker);
        if(catalog!=null)catalog.background();
        if(root!=null)root.removeCallbacks(ticker);
        if(play!=null)play.background();super.onPause();
    }
    @Override protected void onDestroy(){running=false;if(refresh!=null)refresh.stop();worker.shutdownNow();if(catalog!=null)catalog.dispose();if(play!=null)play.dispose();super.onDestroy();}
    interface Drag {void move(float f);}
    static class Rail extends View {
        final Paint p=new Paint(1);float value;final Drag on;
        Rail(Context c,Drag move){super(c);on=move;setContentDescription("Scroll song list");}
        long lastTouch;
        void display(float v){
            if(!Float.isFinite(v))return;
            float next=Math.max(0,Math.min(1,v));
            if(Math.abs(value-next)>.0005f){value=next;invalidate();}
        }
        protected void onDraw(Canvas c){
            float x=getWidth()/2f,r=x*.48f,y=r+value*(getHeight()-2*r);
            p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeWidth(r*.95f);p.setColor(0xf0081021);c.drawLine(x,r,x,getHeight()-r,p);
            p.setStrokeWidth(r*.4f);p.setColor(0xffb2ced8);c.drawLine(x,r,x,getHeight()-r,p);
            p.setColor(0xff081224);c.drawCircle(x,y,r,p);p.setColor(MINT);c.drawCircle(x,y,r*.79f,p);
        }
        @Override public boolean onTouchEvent(MotionEvent e){
            if(e.getAction()==0||e.getAction()==2){
                lastTouch=SystemClock.uptimeMillis();
                float r=getWidth()*.24f;value=Math.min(1,Math.max(0,(e.getY()-r)/(getHeight()-r*2)));
                invalidate();on.move(value);
            }
            return true;
        }
    }
}
