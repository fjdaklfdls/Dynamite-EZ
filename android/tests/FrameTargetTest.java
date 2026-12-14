package org.dynamiteez.android;

// JVM test. No Android device or SDK is required.
public final class FrameTargetTest {
    static void check(int expected,float active,float...available){
        int actual=FrameTarget.choose(active,available,0);
        if(actual!=expected)throw new AssertionError(active+" Hz: "+actual+" expected "+expected);
    }
    static void capped(int expected,int limit,float active,float...available){
        int actual=FrameTarget.choose(active,available,limit);
        if(actual!=expected)throw new AssertionError(limit+" cap on "+active+" Hz: "+actual+" expected "+expected);
    }
    public static void main(String[] args){
        check(120,60,60,90,120);
        check(120,59.94f,59.94f,119.88f);
        check(120,144,144,120,60);
        check(90,60,60,90);
        check(60,59.94f,59.94f,30);
        check(60,60,0,60,0);
        check(60,60,Float.NaN);
        check(60,Float.NaN);
        check(72,144,144);
        check(120,240,240);
        check(90,90);
        check(120,120,0,24,Float.POSITIVE_INFINITY);
        check(120,120,60,120,120,60);
        capped(60,60,120,120);
        capped(60,60,120,60,90,120);
        capped(60,90,120,120);
        capped(90,90,120,60,90,120);
        capped(90,120,90,60,90);
        capped(60,120,60,60);
        capped(120,120,60,60,120);
        capped(60,60,119.88f,119.88f);
        capped(45,60,90,90);
        capped(120,-1,60,120);
        capped(120,45,60,90,120);
        capped(60,60,240,240);
        capped(60,60,60,0,12);
        if(FrameTarget.modeIndex(120,new float[]{120,60,90},60)!=1||
           FrameTarget.modeIndex(120,new float[]{120},60)!=0||
           FrameTarget.modeIndex(90,new float[]{90},60)!=-1)throw new AssertionError("Mode selection");
        System.out.println("Frame target selection passed (26 configurations and 3 mode checks)");
    }
}
