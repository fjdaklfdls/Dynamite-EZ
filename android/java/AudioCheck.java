package org.dynamiteez.android;

import android.media.MediaDataSource;
import android.media.MediaPlayer;
import java.io.IOException;

// The host tests run the frame checks. Android must also be able to open the
// track using the same playback engine as Practice, without starting playback.
final class AudioCheck {
    private static final int[] MPEG1={0,32,40,48,56,64,80,96,112,128,160,192,224,256,320};
    private static final int[] MPEG2={0,8,16,24,32,40,48,56,64,80,96,112,128,144,160};
    private static final int[] RATES={44100,48000,32000};
    static int frame(byte[] b,int at){
        if(at<0||at>b.length-4||(b[at]&255)!=255||(b[at+1]&0xe6)!=0xe2)return 0;
        int version=(b[at+1]>>3)&3,rate=(b[at+2]>>2)&3,code=(b[at+2]&255)>>4;
        if(version==1||rate==3||code==0||code==15||(b[at+3]&3)==2)return 0;
        int hz=RATES[rate]>>(version==3?0:version==2?1:2);
        int size=(version==3?144000*MPEG1[code]:72000*MPEG2[code])/hz+((b[at+2]>>1)&1);
        return at+size<=b.length?size:0;
    }
    static boolean frames(byte[] b){
        int start=0;
        if(b.length>=10&&b[0]=='I'&&b[1]=='D'&&b[2]=='3'){
            for(int i=6;i<10;i++){
                if(b[i]<0)return false;
                start=start*128+b[i];
            }
            start+=10;
        }
        for(int i=start;i<Math.min(b.length-3,start+65536);i++){
            int len=frame(b,i),j=i+len;
            if(len>0&&frame(b,j)>0&&b[i+1]>>1==b[j+1]>>1&&(b[i+2]&12)==(b[j+2]&12))return true;
        }
        return false;
    }
    static void playable(byte[] bytes)throws IOException{
        MediaPlayer p=new MediaPlayer();
        try{
            p.setDataSource(new MediaDataSource(){
                public long getSize(){return bytes.length;}
                public int readAt(long offset,byte[] buffer,int pos,int size){
                    if(offset<0||offset>=bytes.length)return -1;
                    int n=Math.min(size,bytes.length-(int)offset);
                    System.arraycopy(bytes,(int)offset,buffer,pos,n);return n;
                }
                public void close(){}
            });
            p.prepare();
            int ms=p.getDuration();
            if(ms<=0||ms>7200000)throw new IOException("Invalid track length");
        }finally{p.release();}
    }
}
