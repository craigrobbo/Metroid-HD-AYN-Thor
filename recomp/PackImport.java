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
 static void load(Main app,InputStream src)throws IOException{
  File outer=new File(app.home,"pack.tmp"),inner=new File(app.home,"inner.tmp"),out=new File(app.home,"texture-import.tmp");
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
       InputStream template=app.getAssets().open("textures.bin");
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
    if(offset!=72701804)throw new IOException("Incomplete texture data");
   }
   app.install(out,new File(app.home,"textures-v5.bin"));
  }finally{
   if(b!=null)b.recycle();outer.delete();inner.delete();out.delete();
  }
 }
}
