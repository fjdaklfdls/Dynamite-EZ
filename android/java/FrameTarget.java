package org.dynamiteez.android;

// The stored preference is an upper limit. Unity needs an integer rate
// that divides a supported refresh mode, e.g. 60 fps on a 120 Hz panel.
final class FrameTarget {
    static final int AUTO=0, MAX=120;
    static int preference(int value) {
        return value==60||value==90||value==MAX?value:AUTO;
    }
    private static int paced(float rate,int limit) {
        int n=Math.round(rate);
        if(n<30||n>1000)return 0;
        // Round fractional modes such as 59.94 and 119.88 before deciding
        // how many display cycles to allocate to one frame.
        int divisor=(n+limit-1)/limit;
        return Math.min(limit,Math.round(rate/divisor));
    }
    static int choose(float current,float[] rates,int preference) {
        int limit=preference(preference);
        if(limit==AUTO)limit=MAX;
        int best=0;
        for(float hz:rates)best=Math.max(best,paced(hz,limit));
        if(best==0)best=paced(current,limit);
        return best==0?60:best;
    }
    // On older Android versions the window asks for a physical display
    // mode. Prefer a direct match, then the current mode if it fits.
    static int modeIndex(float current,float[] rates,int target) {
        int candidate=-1;
        for(int i=0;i<rates.length;i++){
            if(Math.round(rates[i])==target)return i;
            if(paced(rates[i],target)==target&&
                (candidate<0||Math.round(rates[i])==Math.round(current)))candidate=i;
        }
        return candidate;
    }
    private FrameTarget(){}
}
