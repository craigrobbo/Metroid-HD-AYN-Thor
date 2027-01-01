package uk.thor.atlas;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import java.io.*;
import java.util.*;
import java.util.zip.*;

// Use the trusted layout compiled for the installed 2.0 renderer. Archives
// supply pixels only. Never extract paths or interpret code from the pack.
final class PackImport {
 static Map<String,ZipEntry> index(ZipFile z)throws IOException{
  Map<String,ZipEntry> entries=new HashMap<>();
  Enumeration<? extends ZipEntry> e=z.entries();
  while(e.hasMoreElements()){
   ZipEntry item=e.nextElement();
   if(entries.size()>=16384)throw new IOException("Too many pack files");
   entries.put(item.getName().toLowerCase(Locale.ROOT),item);
  }
  return entries;
 }
 static Bitmap sheet(ZipFile z,ZipEntry entry)throws IOException{
  if(entry==null||entry.getSize()>48L*1024*1024)throw new IOException("Missing or oversized HD 2.0 sheet");
  BitmapFactory.Options o=new BitmapFactory.Options();o.inJustDecodeBounds=true;
  try(InputStream in=z.getInputStream(entry)){BitmapFactory.decodeStream(in,null,o);}
  if(o.outWidth<=0||o.outHeight<=0||(long)o.outWidth*o.outHeight>8000000)
   throw new IOException("Invalid sheet size");
  o.inJustDecodeBounds=false;o.inPremultiplied=false;
  try(InputStream in=z.getInputStream(entry)){
   Bitmap b=BitmapFactory.decodeStream(in,null,o);
   if(b==null)throw new IOException("Cannot decode "+entry.getName());
   return b;
  }
 }
 static void atlas(Main app,File dir)throws IOException{
  try(DataInputStream index=new DataInputStream(new BufferedInputStream(app.getAssets().open("map-index.dat")));
      RandomAccessFile tex=new RandomAccessFile(new File(dir,"textures-v5.bin"),"r");
      OutputStream out=new BufferedOutputStream(new FileOutputStream(new File(dir,"atlas.bin")))){
   byte[][] cache=new byte[65536][];
   byte[] src=new byte[1024],row=new byte[128*4*3];
   for(int y=0;y<384*30;y++){
    for(int x=0;x<32;x++){
     int id=index.readUnsignedShort();
     if(cache[id]==null){
      byte[] tile=cache[id]=new byte[48];
      if(id>0){tex.seek(795500L+(id-1)*1024L);tex.readFully(src);}
      for(int j=0;j<16;j++)for(int c=0;c<3;c++){
       int bg=c==0?1:c==1?5:18,total=0;
       if(id>0)for(int k=0;k<16;k++){
        int pos=4*((j/4*4+k/4)*16+j%4*4+k%4),alpha=src[pos+3]&255;
        total+=(src[pos+c]&255)*alpha+bg*(255-alpha);
       }
       tile[j*3+c]=(byte)(id==0?bg:(total+2040)/4080);
      }
     }
     for(int i=0;i<4;i++)System.arraycopy(cache[id],12*i,row,384*i+12*x,12);
    }
    out.write(row);
   }
  }
 }
 static void raster(RandomAccessFile out,Bitmap bitmap)throws IOException{
  int w=bitmap.getWidth(),h=bitmap.getHeight();
  int[] line=new int[w];java.nio.ByteBuffer buf=java.nio.ByteBuffer.allocate(w*4).order(java.nio.ByteOrder.LITTLE_ENDIAN);
  for(int y=0;y<h;y++){
   bitmap.getPixels(line,0,w,0,y,w,1);buf.clear();buf.asIntBuffer().put(line);out.write(buf.array());
  }
 }
 static void media(Main app,ZipFile z,Map<String,ZipEntry> entries,File dir)throws IOException{
  File art=new File(dir,"art");
  for(String name:("mmtitle mmtitletext5 mmtitletextfooter Letters PauseScreenPower PauseScreenVaria PauseScreenSamusGlow5 PauseScreenMenu PauseScreenBombs PauseScreenHighJump PauseScreenLongBeam PauseScreenScrewAttack PauseScreenMorphBall PauseScreenVariaSuit PauseScreenWaveBeam PauseScreenIceBeam PauseScreenMissiles PauseScreenEnergyTanks").split(" ")){
   ZipEntry entry=entries.get(name.toLowerCase(Locale.ROOT)+".png");
   if(entry==null)throw new IOException("Missing "+name);
   try(InputStream in=z.getInputStream(entry)){Main.copy(in,new File(art,name+".png"),4194304);}
  }
  try(RandomAccessFile out=new RandomAccessFile(new File(dir,"media11.bin"),"rw");
      BufferedReader list=new BufferedReader(new InputStreamReader(app.getAssets().open("streams.txt"),"UTF-8"))){
   out.writeBytes("HDSB");out.seek(512);
   android.graphics.Paint paint=new android.graphics.Paint(3);
   Bitmap sky=Bitmap.createBitmap(852,480,Bitmap.Config.ARGB_8888);
   android.graphics.Canvas canvas=new android.graphics.Canvas(sky);
   for(String name:new String[]{"mmtitle","mmtitletext5","mmtitletextfooter","Letters"}){
    ZipEntry e=entries.get(name.toLowerCase(Locale.ROOT)+".png");
    Bitmap check=sheet(z,e);check.recycle();
    Bitmap img=BitmapFactory.decodeFile(new File(art,name+".png").getPath());
    if(img==null)throw new IOException("Invalid "+name);
    if(name.equals("mmtitle")){
     canvas.drawBitmap(img,null,new android.graphics.Rect(0,0,852,480),paint);raster(out,sky);
    }else if(name.equals("Letters")){
     paint.setColor(-1);paint.setTypeface(android.graphics.Typeface.MONOSPACE);paint.setTextSize(20);
     String extra="abcdefghijklmnopqrstuvwxyz?-";
     for(int i=0;i<64;i++){
      Bitmap g=Bitmap.createBitmap(20,24,Bitmap.Config.ARGB_8888);
      android.graphics.Canvas gc=new android.graphics.Canvas(g);
      int x=i%16*16,y=i/16*16;
      if(i<36)gc.drawBitmap(img,new android.graphics.Rect(x,y,x+16,y+16),new android.graphics.Rect(0,0,20,24),paint);
      else gc.drawText(extra.substring(i-36,i-35),4,18,paint);
      raster(out,g);g.recycle();
     }
    }else{
     canvas.drawBitmap(img,170,0,paint);
     if(name.endsWith("footer"))raster(out,sky);
    }
    img.recycle();
   }
   byte[] buf=new byte[32768];
   for(String line;(line=list.readLine())!=null;){
    int cut=line.indexOf('|'),slot=Integer.parseInt(line.substring(0,cut));
    ZipEntry track=entries.get(line.substring(cut+1));
    if(track==null||track.getSize()<4||track.getSize()>16000000||out.length()+track.getSize()>125000000)throw new IOException("Missing or invalid HD audio");
    int start=(int)out.length();out.seek(slot*4);out.writeInt(Integer.reverseBytes(start));out.seek(start);
    out.writeInt(Integer.reverseBytes((int)track.getSize()));
    try(DataInputStream in=new DataInputStream(z.getInputStream(track))){
     if(in.readInt()!=0x4f676753)throw new IOException("Invalid audio stream");
     out.writeBytes("OggS");
     for(int n;(n=in.read(buf))!=-1;){if(out.getFilePointer()+n>start+4+track.getSize())throw new IOException("Invalid stream length");out.write(buf,0,n);}
     if(out.getFilePointer()!=start+4+track.getSize())throw new IOException("Short audio stream");
    }
   }
  }
 }
 static void load(Main app,InputStream src)throws IOException{
  File outer=new File(app.home,"pack.tmp"),inner=new File(app.home,"inner.tmp"),out=new File(app.home,"texture-import.tmp");
  File dir=new File(app.home,"pending");
  Main.clear(dir);if(!dir.mkdir())throw new IOException("Cannot stage HD pack");
  out=new File(dir,"textures-v5.bin");
  Bitmap b=null;
  try{
   Main.copy(src,outer,768L<<20);
   File archive=outer;
   try(ZipFile z=new ZipFile(outer)){
    ZipEntry nested=index(z).get("openmemetroidhd/metroidhd.zip");
    if(nested!=null){
     try(InputStream in=z.getInputStream(nested)){Main.copy(in,inner,384L<<20);}
     archive=inner;
    }
   }
   try(ZipFile z=new ZipFile(archive);
       BufferedReader lines=new BufferedReader(new InputStreamReader(app.getAssets().open("hd-layout.txt"),"UTF-8"));
       InputStream template=app.getAssets().open("lookup.dat");
       BufferedOutputStream dst=new BufferedOutputStream(new FileOutputStream(out))){
    Map<String,ZipEntry> entries=index(z);
    if(!entries.containsKey("hires.txt"))throw new IOException("Select the Metroid HD 2.0 ZIP");
    String prior="",line;int[] pixels=new int[2048];byte[] row=new byte[8192];
    int offset=0;
    while((line=lines.readLine())!=null){
     String[] f=line.split("[|]");
     int x=Integer.parseInt(f[1]),y=Integer.parseInt(f[2]),w=Integer.parseInt(f[3]),h=Integer.parseInt(f[4]),at=Integer.parseInt(f[5]);
     if(offset==0){
      while(offset<at){int n=template.read(row,0,Math.min(row.length,at-offset));if(n<0)throw new EOFException();dst.write(row,0,n);offset+=n;}
     }
     if(offset!=at)throw new IOException("Invalid texture index");
     if(!prior.equals(f[0])){
      if(b!=null)b.recycle();
      prior=f[0];b=sheet(z,entries.get(prior));
     }
     if(x+w>b.getWidth()||y+h>b.getHeight())throw new IOException("Incompatible HD 2.0 sheet "+prior);
     boolean pose=f[6].equals("1");
     for(int j=0;j<h;j++){
      b.getPixels(pixels,0,w,x,y+j,w,1);
      for(int i=0,k=0;i<w;i++){
       int c=pixels[i];if(pose&&c==0xffff00ff)c=0;
       row[k++]=(byte)(c>>16);row[k++]=(byte)(c>>8);row[k++]=(byte)c;row[k++]=(byte)(c>>>24);
      }
      dst.write(row,0,w*4);offset+=w*4;
     }
    }
    if(offset!=72703852)throw new IOException("Incomplete texture data");
   }
   atlas(app,dir);
   try(ZipFile z=new ZipFile(archive)){media(app,z,index(z),dir);}
   app.install(dir,new File(app.home,"installed"));
  }finally{
   if(b!=null)b.recycle();outer.delete();inner.delete();Main.clear(dir);
  }
 }
}
