// Host test double. Excluded from Android builds.
package android.graphics;
public final class BitmapFactory {
  public static class Options { public boolean inJustDecodeBounds; public int outWidth,outHeight; }
  public static Bitmap decodeByteArray(byte[] b,int a,int n,Options opt) {
    if(n>16 && b[0]==(byte)137 && b[1]==80)opt.outWidth=opt.outHeight=1;
    return null;
  }
}
