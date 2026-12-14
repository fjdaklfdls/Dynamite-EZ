package org.dynamiteez.android;

// Bounds relative to the top-left of the safe area, in pixels. The original
// game's 16:9 canvas is centered in the Unity surface, including the gesture area.
final class FpsLayout {
    final int x,y,width,height,reserve;
    final boolean stacked;
    FpsLayout(int w,int h,float density){
        int side=Math.max(0,(w-(h*16+8)/9)/2);
        int above=Math.max(0,(h-(w*9+15)/16)/2);
        int pad=Math.max(1,Math.round(density));
        int strip=Math.round(18*density);
        boolean useSide=side>=Math.round(20*density);
        reserve=useSide||above>=strip?0:strip;
        stacked=useSide&&side<Math.round(55*density);
        x=useSide?pad:Math.round(4*density);
        y=useSide?Math.round(3*density):pad;
        width=useSide?Math.min(side-2*pad,Math.round((stacked?28:59)*density)):Math.round(59*density);
        height=useSide?Math.round((stacked?27:20)*density):Math.min(Math.round(20*density),Math.max(above,reserve)-2*pad);
    }
    int headerInset(){return reserve==0?x+width:0;}
    int timerInset(){return reserve==0?y+height:0;}
}
