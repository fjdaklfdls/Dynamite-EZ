// Single-disk ZIP32 with stored entries. Emit little-endian records explicitly
// so a Windows round-trip test exercises exactly the iOS writer.
static void put16(Byte *q,DWord v){q[0]=(Byte)v;q[1]=(Byte)(v>>8);}
static void put32(Byte *q,DWord v){put16(q,v);put16(q+2,v>>16);}
static int zipHeaders(Byte *local,Byte *central,DWord pos,DWord size,DWord nameLen,DWord crc){
 if(!nameLen||nameLen>1024||!size||size>63000000||pos>160000000-size)return 0;
 for(int i=0;i<30;i++)local[i]=0;
 for(int i=0;i<46;i++)central[i]=0;
 put32(local,0x04034b50);put16(local+4,20);put16(local+6,0x800);put16(local+12,0x21);
 put32(local+14,crc);put32(local+18,size);put32(local+22,size);put16(local+26,nameLen);
 put32(central,0x02014b50);put16(central+4,20);
 for(int i=4;i<=29;i++)central[i+2]=local[i];
 put32(central+42,pos);
 return 1;
}
static int zipFooter(Byte *last,DWord count,DWord pos,DWord length){
 if(!count||count>2048||length>160000000-22||pos>160000000-22-length)return 0;
 for(int i=0;i<22;i++)last[i]=0;
 put32(last,0x06054b50);put16(last+8,count);put16(last+10,count);
 put32(last+12,length);put32(last+16,pos);return 1;
}
