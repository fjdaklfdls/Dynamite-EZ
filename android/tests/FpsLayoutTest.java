package org.dynamiteez.android;

public final class FpsLayoutTest {
    public static void main(String[] args){
        int tested=0,side=0,top=0,gutter=0;
        for(float dpi:new float[]{1f,1.5f,2f,2.625f,3f,4f})
            for(int h=320;h<=1800;h+=17)
                for(int w=Math.max(560,4*h/3);w<=h*5/2;w+=9){
                    float d=Math.min(dpi,Math.min(w/560f,h/305f));
                    FpsLayout p=new FpsLayout(w,h,d);
                    int gameTop=p.reserve+Math.max(0,(h-p.reserve-(w*9+15)/16)/2);
                    int gameLeft=Math.max(0,(w-((h-p.reserve)*16+8)/9)/2);
                    if(p.x<0||p.y<0||p.width<=0||p.height<=0||
                       p.x+p.width>gameLeft&&p.y+p.height>gameTop)
                        throw new AssertionError("Overlaps game at "+w+" x "+h);
                    if(p.reserve==0){
                        if(p.headerInset()<p.x+p.width||p.timerInset()<p.y+p.height)
                            throw new AssertionError("Overlaps EZ controls");
                        if(gameLeft>0)side++;else top++;
                    }else{
                        if(p.headerInset()!=0||p.timerInset()!=0)throw new AssertionError("Double inset");
                        gutter++;
                    }
                    tested++;
                }
        if(side==0||top==0||gutter==0)throw new AssertionError("Coverage");
        System.out.println("PASS "+tested+" layouts. Side "+side+", above "+top+", reserved "+gutter+".");
    }
}
