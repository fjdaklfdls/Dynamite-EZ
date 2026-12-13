// Full-catalog reader. Only the central directory is retained in memory.
// Untrusted offsets are always checked by subtraction before a read.
typedef unsigned long long ROffset;
typedef int (*RepoRead)(void*,ROffset,Byte*,DWord);
typedef struct { ROffset start; DWord bytes,count,used; } RepoDirectory;
typedef struct { ZipPart part; ROffset offset; DWord flags; } RepoFile;
static ROffset repo64(const Byte *v){return le32(v)|((ROffset)le32(v+4)<<32);}
static int repoDirectory(RepoDirectory *d,ROffset length,RepoRead readAt,void *ctx,Byte *tail){
 if(!tail||length<22||length>12000000000ULL)return 0;
 DWord n=(DWord)(length>65557?65557:length);
 if(!readAt(ctx,length-n,tail,n))return 0;
 for(DWord i=n-22;;i--){
  const Byte *e=tail+i;
  if(le32(e)==0x06054b50&&le16(e+20)==n-i-22){
   ROffset end=length-n+i,start=le32(e+16),size=le32(e+12),count=le16(e+10);
   if(le32(e+4)||le16(e+8)!=count)return 0;
   Byte loc[20],z[56];
   int zip64=end>=20&&readAt(ctx,end-20,loc,20)&&le32(loc)==0x07064b50;
   if(zip64){
    ROffset at=repo64(loc+8);
    if(le32(loc+4)||le32(loc+16)!=1||at>end-20||end-20-at<56||
       !readAt(ctx,at,z,56)||le32(z)!=0x06064b50||repo64(z+4)!=end-20-at-12||
       repo64(z+16)||repo64(z+24)!=repo64(z+32))return 0;
    if((count!=65535&&count!=repo64(z+32))||(size!=0xffffffffU&&size!=repo64(z+40))||
       (start!=0xffffffffU&&start!=repo64(z+48)))return 0;
    start=repo64(z+48);size=repo64(z+40);count=repo64(z+32);end=at;
   }else if(start==0xffffffffU||size==0xffffffffU||count==65535)return 0;
   if(!count||count>30000||size>16777216||size<count*46||start>end||size!=end-start)return 0;
   *d=(RepoDirectory){start,(DWord)size,(DWord)count,0};return 1;
  }
  if(!i)return 0;
 }
}
static int repoNext(RepoDirectory *d,const Byte *directory,RepoFile *out){
 if(!d->count||d->used>d->bytes||d->bytes-d->used<46)return 0;
 const Byte *e=directory+d->used;
 DWord len=le16(e+28),extra=le16(e+30),step=46+len+extra+le16(e+32);
 DWord flags=le16(e+8),method=le16(e+10);
 if(le32(e)!=0x02014b50||!len||len>1024||step>d->bytes-d->used||le16(e+34)||
     (flags&~0x80eU)||(method!=0&&method!=8)||(le16(e+40)&0170000)==0120000)return 0;
 for(DWord j=0;j<len;j++)if(e[46+j]<32||e[46+j]=='\\')return 0;
 ROffset fields[3]={le32(e+24),le32(e+20),le32(e+42)};
 const Byte *p=e+46+len;
 int found=0;
 while(extra){
  if(extra<4||le16(p+2)>extra-4)return 0;
  DWord n=le16(p+2);
  if(le16(p)==1){
   if(found++)return 0;
   DWord j=0;
   for(int k=0;k<3;k++)if(fields[k]==0xffffffffU){
    if(n-j<8)return 0;
    fields[k]=repo64(p+4+j);j+=8;
   }
  }
  p+=4+n;extra-=4+n;
 }
 ROffset size=fields[0],packed=fields[1],pos=fields[2];
 if((!found&&pos==0xffffffffU)||size>63000000||packed>64000000||(!method&&size!=packed)||
     pos>d->start||d->start-pos<30+len||packed>d->start-pos-30-len)return 0;
 *out=(RepoFile){{e+46,0,len,(DWord)size,(DWord)packed,method,le32(e+16),flags&0x800},pos,flags};
 d->used+=step;--d->count;
 return d->count?d->used<d->bytes:d->used==d->bytes;
}
static int repoReadFile(RepoFile file,ROffset end,RepoRead readAt,void *ctx,Byte *packed){
 ZipPart a=file.part;Byte local[30+1024];
 if(!packed||!a.packed||!a.size||a.nameLen>1024||file.offset>end||end-file.offset<30+a.nameLen||
    !readAt(ctx,file.offset,local,30+a.nameLen)||le32(local)!=0x04034b50||
    le16(local+6)!=file.flags||le16(local+8)!=a.method||le16(local+26)!=a.nameLen)return 0;
 for(DWord i=0;i<a.nameLen;i++)if(local[30+i]!=a.name[i])return 0;
 DWord skip=30+a.nameLen+le16(local+28);
 return skip<=end-file.offset&&a.packed<=end-file.offset-skip&&readAt(ctx,file.offset+skip,packed,a.packed);
}
