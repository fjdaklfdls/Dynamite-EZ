package org.dynamiteez.android;

import android.content.SharedPreferences;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.util.Log;
import android.view.*;

// Window and Surface changes run on the UI thread. Unity's separate
// target is applied by the existing player-thread pump after startup.
final class FrameRate implements SurfaceHolder.Callback, DisplayManager.DisplayListener {
    private final EZActivity owner;
    private final DisplayManager displays;
    private final SharedPreferences preferences;
    private static final String LIMIT="frameRateLimit";
    private int choice;
    private SurfaceHolder holder;
    private boolean active;
    private int displayId=-1;
    volatile int target=60;

    FrameRate(EZActivity owner){
        this.owner=owner;
        displays=owner.getSystemService(DisplayManager.class);
        preferences=owner.getSharedPreferences("ez_display",EZActivity.MODE_PRIVATE);
        choice=FrameTarget.preference(preferences.getInt(LIMIT,FrameTarget.AUTO));
    }
    int choice(){return choice;}
    void select(int fps){
        int limit=FrameTarget.preference(fps);
        if(choice==limit)return;
        choice=limit;
        preferences.edit().putInt(LIMIT,choice).apply();
        refresh(true);
    }
    private static SurfaceHolder find(View view){
        if(view instanceof SurfaceView)return ((SurfaceView)view).getHolder();
        if(view instanceof ViewGroup){
            ViewGroup group=(ViewGroup)view;
            for(int i=0;i<group.getChildCount();i++){
                SurfaceHolder h=find(group.getChildAt(i));
                if(h!=null)return h;
            }
        }
        return null;
    }
    void resume(){
        if(active)return;
        active=true;
        if(displays!=null)displays.registerDisplayListener(this,owner.ui);
        refresh(true);
    }
    void stop(){
        if(!active)return;
        active=false;
        if(displays!=null)displays.unregisterDisplayListener(this);
        if(holder!=null){holder.removeCallback(this);holder=null;}
    }
    void refresh(boolean rebind){
        if(!active)return;
        Window w=owner.getWindow();
        Display d=w.getDecorView().getDisplay();
        if(d==null)d=owner.getWindowManager().getDefaultDisplay();
        if(d==null||!d.isValid())return;
        Display.Mode current=d.getMode();
        Display.Mode[] modes=d.getSupportedModes();
        float[] rates=new float[modes.length];
        for(int i=0;i<modes.length;i++){
            Display.Mode m=modes[i];
            if(m.getPhysicalWidth()==current.getPhysicalWidth()&&m.getPhysicalHeight()==current.getPhysicalHeight())
                rates[i]=m.getRefreshRate();
        }
        int next=FrameTarget.choose(current.getRefreshRate(),rates,choice);
        boolean changed=displayId!=d.getDisplayId()||next!=target;
        displayId=d.getDisplayId();target=next;
        WindowManager.LayoutParams lp=w.getAttributes();
        if(Build.VERSION.SDK_INT<30){
            int index=FrameTarget.modeIndex(current.getRefreshRate(),rates,next);
            int id=index<0?0:modes[index].getModeId();
            if(lp.preferredDisplayModeId!=id){lp.preferredDisplayModeId=id;w.setAttributes(lp);}
        }else if(lp.preferredRefreshRate!=next){
            lp.preferredRefreshRate=next;w.setAttributes(lp);
        }
        if(changed){
            Log.i(EZActivity.TAG,"Display "+current.getRefreshRate()+" Hz, Unity target "+next);
            owner.updateFrameLabel();
        }
        if(Build.VERSION.SDK_INT<30)return;
        SurfaceHolder h=find(owner.player instanceof View?(View)owner.player:w.getDecorView());
        if(h!=holder){
            if(holder!=null)holder.removeCallback(this);
            holder=h;
            if(h!=null)h.addCallback(this);
            rebind=true;
        }
        if(holder!=null&&(changed||rebind))hint(holder);
    }
    private void hint(SurfaceHolder h){
        if(Build.VERSION.SDK_INT<30||!active||h!=holder)return;
        Surface s=h.getSurface();
        if(s==null||!s.isValid())return;
        try{s.setFrameRate(target,Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);}
        catch(IllegalArgumentException|IllegalStateException e){
            Log.w(EZActivity.TAG,"Display ignored the requested surface rate",e);
        }
    }
    public void surfaceCreated(SurfaceHolder h){hint(h);}
    public void surfaceChanged(SurfaceHolder h,int format,int width,int height){hint(h);}
    public void surfaceDestroyed(SurfaceHolder h){}
    public void onDisplayChanged(int id){if(id==displayId)refresh(false);}
    public void onDisplayAdded(int id){}
    public void onDisplayRemoved(int id){}
}
