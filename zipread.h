// Read-only ZIP32 for chart bundles. Entries never supply disk paths.
// The test build on Windows uses the identical parser with a zlib adapter.
typedef unsigned char Byte;
typedef unsigned int DWord;
typedef struct { const Byte *p; DWord directory,offset,end,count,total; } ZipReader;
typedef struct { const Byte *name,*payload; DWord nameLen,size,packed,method,crc,utf8; } ZipPart;
static DWord le16(const Byte *p){return p[0]|(DWord)p[1]<<8;}
static DWord le32(const Byte *p){return le16(p)|le16(p+2)<<16;}
static int openZip(ZipReader *r,const Byte *p,DWord n){
 if(!p||n<22||n>160000000)return 0;
 for(DWord i=n-22;;--i){
  const Byte *e=p+i;
  if(le32(e)==0x06054b50&&le16(e+20)==n-i-22){
   DWord start=le32(e+16),num=le16(e+10);
   if(start>i||i-start!=le32(e+12)||le32(e+4)||le16(e+8)!=num||!num||num>2048)return 0;
   *r=(ZipReader){p,start,start,i,num,0};return 1;
  }
  if(!i||n-i>=65557)break;
 }
 return 0;
}
static int nextPart(ZipReader *r,ZipPart *part){
 if(!r->count||r->offset>r->end||r->end-r->offset<46)return 0;
 const Byte *e=r->p+r->offset;
 DWord len=le16(e+28),skip=46+len+le16(e+30)+le16(e+32);
 DWord flags=le16(e+8),method=le16(e+10),size=le32(e+24),packed=le32(e+20),pos=le32(e+42);
 if(le32(e)!=0x02014b50||!len||len>1024||skip>r->end-r->offset||
    (flags&~0x80eU)||(method!=0&&method!=8)||le16(e+34)||
    (le16(e+40)&0170000)==0120000||size>63000000||packed>64000000||
    (!method&&packed!=size)||size>240000000-r->total||pos>r->directory||r->directory-pos<30)return 0;
 const Byte *f=r->p+pos;
 DWord local=30+len+le16(f+28);
 if(le32(f)!=0x04034b50||le16(f+6)!=flags||le16(f+8)!=method||le16(f+26)!=len||
    local>r->directory-pos||packed>r->directory-pos-local)return 0;
 for(DWord i=0;i<len;i++)if(e[46+i]!=f[30+i]||e[46+i]<32)return 0;
 *part=(ZipPart){e+46,f+local,len,size,packed,method,le32(e+16),flags&0x800};
 r->total+=size;r->offset+=skip;--r->count;
 return r->count||r->offset==r->end;
}
#ifndef DT_DIRECTORY_TEST
#ifndef DT_ZLIB_TEST
// Public zlib 1.x LP64 ABI on arm64 iOS.
typedef struct {
 const Byte *next_in; unsigned avail_in; unsigned long total_in;
 Byte *next_out; unsigned avail_out; unsigned long total_out;
 void *msg,*state,*zalloc,*zfree,*opaque; int data_type; unsigned long adler,reserved;
} DTStream;
_Static_assert(sizeof(DTStream)==112,"zlib LP64");
extern const char *zlibVersion(void);
extern int inflateInit2_(DTStream*,int,const char*,int),inflate(DTStream*,int),inflateEnd(DTStream*);
extern unsigned long crc32(unsigned long,const Byte*,unsigned);
#endif
static int unpackPart(ZipPart part,Byte *out){
 if(!out||!part.size)return 0;
 if(!part.method)memcpy(out,part.payload,part.size);
 else{
  DTStream s={0};s.next_in=part.payload;s.avail_in=part.packed;s.next_out=out;s.avail_out=part.size;
  if(inflateInit2_(&s,-15,zlibVersion(),sizeof(s)))return 0;
  int rc=inflate(&s,4);inflateEnd(&s);
  if(rc!=1||s.total_in!=part.packed||s.total_out!=part.size)return 0;
 }
 return (DWord)crc32(0,out,part.size)==part.crc;
}
#endif
