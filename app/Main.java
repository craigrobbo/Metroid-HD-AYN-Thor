package uk.thor.atlas;

import android.app.*;
import android.os.*;
import android.content.*;
import android.graphics.*;
import android.hardware.display.DisplayManager;
import android.media.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.util.zip.*;
import java.util.concurrent.locks.LockSupport;

public class Main extends Activity implements DisplayManager.DisplayListener {
 static {System.loadLibrary("retro");System.loadLibrary("atlas");}
 static native int openCore(String root,String profile);
 String profile;boolean plain;
 static native void surface(Surface s);
 static native int frame(int keys,short[] sound,int[] stats);
 static native boolean slot(boolean load);
 static native void closeCore();
 static native String inspectHD(int[] info);
 volatile String hdSummary="";
 volatile boolean hasPack;
 volatile boolean starting;
 static final int DARK=0xff061321,TEAL=0xff49baff,WHITE=0xffe4f3ff,MUTED=0xff95b6ce,GOLD=0xffffc362,PANEL=0xff10293d;
 File home,run;
 DisplayManager dm;
 Presentation second;
 Board board;
 FrameLayout stage;
 volatile int pad,stick,command;
 volatile boolean active,paused,quit;
 volatile Surface output;
 volatile int generation;
 Thread worker;
 boolean busy,probe;
 TextView info;
 String message="";
 long until;
 int[] data=new int[135];
 BitSet seen=new BitSet(1024),rooms=new BitSet(1024);
 int px=-1,py=-1;
 int dp(int x){return (int)(getResources().getDisplayMetrics().density*x);}
 void hide(Window w){w.getDecorView().setSystemUiVisibility(5894);}
 public void onCreate(Bundle b){
  super.onCreate(b);home=getFilesDir();dm=getSystemService(DisplayManager.class);
  getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
  dm.registerDisplayListener(this,null);menu(lastRun());
 }
 // Store a few checkpoints only, never a frame-by-frame log.
 void checkpoint(String stageName){
  getSharedPreferences("launch",MODE_PRIVATE).edit().putString("phase",stageName).commit();
 }
 String lastRun(){
  String phase=getSharedPreferences("launch",MODE_PRIVATE).getString("phase","");
  if(phase.isEmpty())return "";
  String note="Previous session stopped at "+phase;
  if(Build.VERSION.SDK_INT>=30)try{
   java.util.List<ApplicationExitInfo> exits=getSystemService(ActivityManager.class).getHistoricalProcessExitReasons(getPackageName(),0,1);
   if(!exits.isEmpty()){
    ApplicationExitInfo exit=exits.get(0);
    String why="Android exit "+exit.getReason();
    switch(exit.getReason()){
     case ApplicationExitInfo.REASON_CRASH_NATIVE:why="Native crash";break;
     case ApplicationExitInfo.REASON_CRASH:why="App crash";break;
     case ApplicationExitInfo.REASON_LOW_MEMORY:why="Low memory";break;
     case ApplicationExitInfo.REASON_ANR:why="App unresponsive";break;
     case ApplicationExitInfo.REASON_USER_REQUESTED:why="Closed by user";break;
    }
    note+=" • "+why+" ("+exit.getStatus()+")";
   }
  }catch(RuntimeException ignored){}
  return note;
 }
 public void onResume(){super.onResume();active=true;hide(getWindow());if(stage!=null)panels();}
 public void onPause(){active=false;pad=stick=0;super.onPause();}
 public void onDestroy(){quit=true;dm.unregisterDisplayListener(this);dismiss();super.onDestroy();}
 public void onDisplayAdded(int id){if(stage!=null)panels();}
 public void onDisplayRemoved(int id){if(stage!=null)panels();}
 public void onDisplayChanged(int id){
  if(stage==null)return;
  Display d=dm.getDisplay(id);
  if(second==null&&d!=null&&d.getState()==Display.STATE_ON&&id!=getWindowManager().getDefaultDisplay().getDisplayId())panels();
  else if(second!=null&&second.getDisplay().getDisplayId()==id&&d!=null&&d.getState()==Display.STATE_OFF)panels();
 }
 void dismiss(){if(second!=null){second.dismiss();second=null;}}
 TextView label(String text,int size,int col){
  TextView v=new TextView(this);v.setText(text);v.setTextSize(size);v.setTextColor(col);v.setGravity(Gravity.CENTER);
  v.setTypeface(Typeface.MONOSPACE,Typeface.BOLD);v.setPadding(dp(6),dp(5),dp(6),dp(5));return v;
 }
 void button(LinearLayout row,String title,boolean accent,Runnable cb){
  TextView v=label(title,15,accent?DARK:WHITE);v.setBackgroundColor(accent?TEAL:PANEL);
  v.setFocusable(true);v.setOnFocusChangeListener((view,f)->view.setBackgroundColor(f?GOLD:accent?TEAL:PANEL));
  v.setOnClickListener(x->{if(!busy)cb.run();});
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,dp(50),1);p.setMargins(dp(4),dp(4),dp(4),dp(4));row.addView(v,p);
 }
 void menu(String note){
  profile=null;
  dismiss();stage=null;board=null;worker=null;busy=false;output=null;
  ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setBackgroundColor(DARK);
  LinearLayout col=new LinearLayout(this);col.setOrientation(1);col.setGravity(Gravity.CENTER);col.setPadding(dp(40),dp(10),dp(40),dp(10));scroll.addView(col);
  col.addView(label("ATLAS   /   DUAL   0.4",26,TEAL));
  boolean rom=new File(home,"Game.nes").isFile(),pack=new File(home,"HdPacks/Game/hires.txt").isFile();
  col.addView(label((rom?"NES READY":"NO ROM")+"     •     "+(pack?"HD FILES FOUND":"NO HD PACK"),13,MUTED));
  LinearLayout a=new LinearLayout(this),b=new LinearLayout(this);col.addView(a);col.addView(b);
  button(a,"Import .nes",false,()->pick(1));button(a,"Import HD .zip",false,()->pick(2));
  button(b,"Test both screens",false,()->launch(true));
  button(b,pack?"Play HD":"Play",true,()->{if(rom){plain=false;launch(false);}else info.setText("Import your own NES file first.");});
  if(pack&&rom){LinearLayout d=new LinearLayout(this);col.addView(d);button(d,"Troubleshoot • Play without HD",false,()->{plain=true;launch(false);});}
  info=label(note.isEmpty()?"Use the original US ROM and a trusted pack ZIP containing hires.txt.":note,13,GOLD);col.addView(info);
  col.addView(label("Back returns here   /   R1 changes tabs   /   L1 pauses",12,MUTED));
  setContentView(scroll);hide(getWindow());
 }
 void pick(int type){startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"),type);}
 static void copy(InputStream in,File f,long limit)throws IOException{
  byte[] buf=new byte[65536];f.getParentFile().mkdirs();
  try(OutputStream out=new FileOutputStream(f)){int n;while((n=in.read(buf))!=-1){if((limit-=n)<0)throw new IOException("File too large");out.write(buf,0,n);}}
 }
 static void clear(File f)throws IOException{
  File[] files=f.listFiles();if(files!=null)for(File x:files)clear(x);
  if(f.exists()&&!f.delete())throw new IOException("Cannot clear staged files");
 }
 void install(File temp,File dest)throws IOException{
  dest.getParentFile().mkdirs();File old=new File(home,"previous");clear(old);
  if(dest.exists()&&!dest.renameTo(old))throw new IOException("Cannot back up import");
  if(!temp.renameTo(dest)){old.renameTo(dest);throw new IOException("Cannot install import");}
  clear(old);
 }
 void unpack(InputStream src)throws IOException{
  File temp=new File(home,"staging");clear(temp);temp.mkdirs();
  try{
   File pack=extract(src,temp,true);
   if(pack==null)throw new IOException("No hires.txt. Choose the inner MetroidHD.zip.");
   install(pack,new File(home,"HdPacks/Game"));
  }finally{clear(temp);}
 }
 File extract(InputStream src,File temp,boolean outer)throws IOException{
  File pack=null,nested=null;long remaining=2147483648L;
  try(ZipInputStream z=new ZipInputStream(new BufferedInputStream(src))){
   int count=0;ZipEntry entry;
   while((entry=z.getNextEntry())!=null){
    if(++count>24000)throw new IOException("Too many entries");
    String n=entry.getName().replace('\\','/');
    if(entry.isDirectory()||n.startsWith("__MACOSX/"))continue;
    if(outer&&n.equalsIgnoreCase("OpenMeMetroidHD/MetroidHD.zip")){
     nested=new File(temp,"atlas-inner.zip");copy(z,nested,536870912L);break;
    }
    if(outer&&n.startsWith("OpenMeMetroidHD/AlternateArtAndMusic/"))continue;
    File dest=new File(temp,n);
    if(!dest.getCanonicalPath().startsWith(temp.getCanonicalPath()+"/")||dest.exists())throw new IOException("Unsafe or duplicate ZIP entry");
    copy(z,dest,remaining);remaining-=dest.length();
    if(dest.getName().equalsIgnoreCase("hires.txt")){
     if(pack!=null)throw new IOException("Choose one pack with a single hires.txt");
     if(!dest.getName().equals("hires.txt")&&!dest.renameTo(new File(dest.getParentFile(),"hires.txt")))throw new IOException("Cannot rename hires.txt");
     pack=dest.getParentFile();
    }
   }
  }
  if(nested!=null){
   File inner=new File(temp,"inner");inner.mkdirs();
   try(InputStream input=new FileInputStream(nested)){return extract(input,inner,false);}
  }
  return pack;
 }
 public void onActivityResult(int type,int result,Intent intent){
  super.onActivityResult(type,result,intent);if(result!=RESULT_OK||intent==null)return;
  busy=true;info.setText("Importing into private storage…");
  new Thread(()->{
   try(InputStream src=getContentResolver().openInputStream(intent.getData())){
    if(src==null)throw new IOException("Cannot open file");
    if(type==1){
     File t=new File(home,"import.tmp");copy(src,t,8388608);
     try(DataInputStream d=new DataInputStream(new FileInputStream(t))){if(t.length()<16400||d.readInt()!=0x4e45531a)throw new IOException("Expected an iNES .nes file");}
     install(t,new File(home,"Game.nes"));
    }else unpack(src);
    runOnUiThread(()->menu(type==1?"ROM imported.":"HD files copied. Select Play HD to verify graphics."));
   }catch(Exception e){runOnUiThread(()->menu("Import failed • "+e.getMessage()));}
  }).start();
 }
 String digest(File f)throws Exception{
  java.security.MessageDigest md=java.security.MessageDigest.getInstance("SHA-1");
  try(InputStream in=new FileInputStream(f)){byte[] b=new byte[32768];int n;while((n=in.read(b))!=-1)md.update(b,0,n);}
  StringBuilder r=new StringBuilder();for(byte v:md.digest())r.append(String.format(Locale.ROOT,"%02X",v&255));return r.toString();
 }
 void launch(boolean test){
  probe=test;run=test?new File(home,"diagnostic"):home;
  if(test)try{
   for(String asset:new String[]{"Probe.nes","hires.txt"})try(InputStream s=getAssets().open(asset)){
    copy(s,new File(run,asset.endsWith("nes")?"Game.nes":"HdPacks/Game/hires.txt"),65536);
   }
  }catch(Exception e){menu(e.toString());return;}
  if(test)plain=false;
  if(plain)try(InputStream i=new FileInputStream(new File(home,"Game.nes"))){run=new File(home,"plain");copy(i,new File(run,"Game.nes"),8388608);}catch(Exception ex){menu(ex.toString());return;}
  rooms.clear();
  if(!test)try(RandomAccessFile f=new RandomAccessFile(new File(run,"Game.nes"),"r")){
   f.seek(6);int flags=f.readUnsignedByte(),extra=f.readUnsignedByte();
   if(((flags>>4)|(extra&240))==1){
    f.seek(0x254e+((flags&4)!=0?512:0));
    for(int i=0;i<1024;i++)if(f.readUnsignedByte()!=255)rooms.set(i);
    if(rooms.cardinality()<100||rooms.cardinality()>900)rooms.clear();
   }
  }catch(IOException ignored){rooms.clear();}
  hdSummary="";hasPack=false;starting=true;nav.clear();quit=paused=false;pad=stick=command=0;px=py=-1;seen.clear();data=new int[135];message="";until=0;
  stage=new FrameLayout(this);stage.setBackgroundColor(Color.BLACK);setContentView(stage);
  SurfaceView v=new SurfaceView(this);v.getHolder().addCallback(new SurfaceHolder.Callback(){
   public void surfaceCreated(SurfaceHolder h){output=h.getSurface();generation++;}
   public void surfaceChanged(SurfaceHolder h,int f,int w,int ht){output=h.getSurface();generation++;}
   public void surfaceDestroyed(SurfaceHolder h){output=null;generation++;}
  });
  stage.addView(v,new FrameLayout.LayoutParams(-2,-1,Gravity.CENTER));
  stage.addOnLayoutChangeListener((obj,l,t,r,b,ol,ot,or,ob)->{
   int x=Math.min(r-l,(b-t)*4/3);ViewGroup.LayoutParams a=v.getLayoutParams();
   if(a.width!=x){a.width=x;a.height=x*3/4;v.setLayoutParams(a);}
  });
  panels();worker=new Thread(this::play,"NES");worker.start();
 }
 void panels(){
  dismiss();if(board!=null&&board.getParent()==stage)stage.removeView(board);
  for(Display d:dm.getDisplays()){
   if(d.getDisplayId()==getWindowManager().getDefaultDisplay().getDisplayId()||d.getState()==Display.STATE_OFF)continue;
   if(d.getName().toLowerCase(Locale.ROOT).contains("virtual"))continue;
   try{
    second=new Presentation(this,d){public boolean dispatchKeyEvent(KeyEvent e){return Main.this.dispatchKeyEvent(e)||super.dispatchKeyEvent(e);}};
    board=new Board(second.getContext());second.setContentView(board);second.show();hide(second.getWindow());return;
   }catch(RuntimeException ex){dismiss();}
  }
  board=new Board(this);stage.addView(board,new FrameLayout.LayoutParams(dp(280),dp(215),Gravity.RIGHT|Gravity.BOTTOM));
  board.setVisibility(View.GONE);Toast.makeText(this,"Single display • R1 shows the panel",Toast.LENGTH_LONG).show();
 }
 void flash(String m){message=m;until=SystemClock.uptimeMillis()+2200;if(board!=null)board.invalidate();}
 void update(int[] v){
  if(stage==null)return;
  if(data[7]==0&&v[7]>0&&v[7]<=256&&new File(run,"HdPacks/Game/hires.txt").exists())flash("Standard resolution • check pack");
  data=v;
  if(v[0]==0&&(v[1]==3||v[1]==5)&&v[2]<32&&v[3]<32){px=v[2];py=v[3];seen.set(py*32+px);nav.read(v);}
  if(board!=null)board.invalidate();
 }
 void play(){
  AudioTrack audio=null;boolean loaded=false;String outcome="";
  try{
   checkpoint("checking files");
   File hd=new File(run,"HdPacks/Game/hires.txt");
   String hash=digest(new File(run,"Game.nes"));
   profile=hash+"-"+(hd.exists()?digest(hd):"stock");
   hasPack=hd.exists();
   boolean needsPatch=false;
   if(hasPack){
    boolean has=false,match=false;
    try(BufferedReader r=new BufferedReader(new FileReader(hd))){
     String l;while((l=r.readLine())!=null)if(l.startsWith("<patch>")){
      has=true;if(l.trim().toUpperCase(Locale.ROOT).endsWith(hash)){match=true;break;}
     }
    }
    needsPatch=has;
    if(has&&!match)throw new IOException("The HD patch expects a different ROM. Check the original US dump.");
   }
   String oldMap=getSharedPreferences("maps",0).getString(profile,"");
   if(!oldMap.isEmpty())runOnUiThread(()->seen.or(BitSet.valueOf(android.util.Base64.decode(oldMap,0))));
   checkpoint(hasPack?"HD pack loading":"NES loading");
   int rate=openCore(run.getAbsolutePath(),profile);if(rate<=0)throw new IOException("Could not load NES file or pack");loaded=true;
   if(hasPack){
    checkpoint("HD pack verification");
    int[] h=new int[6];String failure=inspectHD(h);
    if(!failure.isEmpty())throw new IOException(failure);
    if(h[0]==0)throw new IOException("HD loader rejected hires.txt. Check the ZIP version.");
    if(needsPatch&&h[4]!=1)throw new IOException("Missing or invalid ROM patch. Check that mmm.ips is inside the HD ZIP.");
    if(!probe&&h[1]==0&&h[2]==0)throw new IOException("No replacement graphics found. Check the HD pack.");
    hdSummary=h[0]+"×   /   "+h[1]+" sheets   /   "+h[2]+" tiles"+(h[4]==1?"   /   Patched":"")+(h[3]>0?"   /   Paths fixed "+h[3]:"");
   }
   checkpoint("audio and display setup");
   starting=false;
   int min=AudioTrack.getMinBufferSize(rate,12,2);
   audio=new AudioTrack(3,rate,12,2,Math.max(16384,min*2),AudioTrack.MODE_STREAM);audio.play();
   short[] buf=new short[8192];int tick=0,old=-1;long due=System.nanoTime();
   while(!quit){
    if(command!=0){
     boolean load=command==2;command=0;boolean ok=slot(load);
     runOnUiThread(()->{if(ok&&load)nav.clear();flash(ok?(load?"State restored":"State saved"):"State unavailable");});
    }
    if(old!=generation){old=generation;surface(output);}
    if(paused||!active||output==null){Thread.sleep(25);due=System.nanoTime();continue;}
    if(tick==0||tick==1||tick==30||tick==120||tick==600)
     checkpoint((hasPack?"HD":"NES")+(tick==0?" first frame":" after "+tick+" frames"));
    int[] v=tick++%4==0?new int[135]:null;int n=frame(pad|stick,buf,v);
    if(n>0)audio.write(buf,0,n);if(v!=null)runOnUiThread(()->update(v));
    due+=16639267L;long wait=due-System.nanoTime();if(wait>0)LockSupport.parkNanos(wait);else if(wait< -100000000)due=System.nanoTime();
   }
  }catch(Exception e){outcome=e.toString();}
  finally{if(audio!=null)audio.release();surface(null);if(loaded)closeCore();checkpoint("");}
  String note=outcome;runOnUiThread(()->{if(profile!=null&&!seen.isEmpty())getSharedPreferences("maps",0).edit().putString(profile,android.util.Base64.encodeToString(seen.toByteArray(),2)).apply();
  if(!isDestroyed())menu(note);});
 }
 public void onBackPressed(){if(stage!=null){quit=true;}else if(!busy)super.onBackPressed();}
 public boolean dispatchKeyEvent(KeyEvent e){
  if(stage==null)return super.dispatchKeyEvent(e);
  boolean down=e.getAction()==0;int bit;
  switch(e.getKeyCode()){
   case 4:if(down)quit=true;return true;
   case 96:bit=8;break;case 97:bit=0;break;
   case 108:bit=3;break;case 109:bit=2;break;
   case 19:bit=4;break;case 20:bit=5;break;case 21:bit=6;break;case 22:bit=7;break;
   case 102:if(down&&e.getRepeatCount()==0){paused=!paused;board.invalidate();}return true;
   case 103:if(down&&e.getRepeatCount()==0){
    if(second==null&&board.getVisibility()!=0)board.setVisibility(0);
    else if(second==null&&board.tab==2){board.tab=0;board.setVisibility(8);}
    else board.tab=(board.tab+1)%3;board.invalidate();
   }return true;
   default:return super.dispatchKeyEvent(e);
  }
  pad=down?pad|(1<<bit):pad&~(1<<bit);return true;
 }
 public boolean onGenericMotionEvent(MotionEvent e){
  if(stage==null||!e.isFromSource(InputDevice.SOURCE_JOYSTICK))return super.onGenericMotionEvent(e);
  float x=e.getAxisValue(15)+e.getAxisValue(0),y=e.getAxisValue(16)+e.getAxisValue(1);
  stick=(x<-.5?64:x>.5?128:0)|(y<-.5?16:y>.5?32:0);return true;
 }
 final Nav nav=new Nav();
 class Board extends View {
  final int ink=0xff030b1b,ice=0xff8edaff,blue=0xff188bff,line=0xff205084,deep=0xff0a2040;
  final Paint p=new Paint(3);
  final Typeface face=Typeface.create("sans-serif-condensed",1);
  int tab,select,mode;
  float zoom=1,xoff,yoff,tx,ty,fx,fy;
  boolean drag,follow=true;
  long confirm;
  float ax,ay,ox,oy;
  final String[] tabs={"MAP","EQUIPMENT","SYSTEM"};
  final String[] gears={"Bombs","High jump","Long beam","Screw attack","Morph ball","Varia suit","Wave beam","Ice beam"};
  Board(Context c){super(c);setBackgroundColor(ink);p.setTypeface(face);}
  void box(Canvas c,float x,float y,float w,float h,int col){p.setColor(col);c.drawRect(x,y,x+w,y+h,p);}
  void edge(Canvas c,float x,float y,float w,float h,int col){
   box(c,x,y,w,1,col);box(c,x,y+h-1,w,1,col);box(c,x,y,1,h,col);box(c,x+w-1,y,1,h,col);
  }
  void dot(Canvas c,float x,float y,float r,int col){p.setColor(col);c.drawCircle(x,y,r,p);}
  void stroke(Canvas c,float x,float y,float xx,float yy,float weight,int col){
   p.setStrokeWidth(weight);p.setColor(col);c.drawLine(x,y,xx,yy,p);p.setStrokeWidth(1);
  }
  void text(Canvas c,String s,float x,float y,float size,int col){
   p.setTextAlign(Paint.Align.CENTER);p.setColor(col);p.setTextSize(size);c.drawText(s,x,y,p);
  }
  void tag(Canvas c,String s,float x,float y,float size,int col){
   p.setTextAlign(Paint.Align.LEFT);p.setColor(col);p.setTextSize(size);c.drawText(s,x,y,p);
  }
  void key(Canvas c,String title,int x,int y,int w,int h,boolean on){
   box(c,x,y,w,h,on?0xff0956a4:deep);edge(c,x,y,w,h,on?ice:line);
   box(c,x,y,14,2,on?WHITE:TEAL);box(c,x+w-14,y+h-2,14,2,on?WHITE:TEAL);
   text(c,title,x+w/2f,y+h*.5f+7,h>47?21:18,on?WHITE:ice);
  }
  void header(Canvas c,int s){
   int en=(data[5]>>4)*100+(data[5]&15)*10+(data[4]>>4);
   int region=px<0?0:Nav.area(px,py);
   box(c,0,0,800,62,0xff0a2040);box(c,0,60,800,2,blue);box(c,13,11,5,38,Nav.colors[region]);
   tag(c,probe?"DIAGNOSTIC":px<0?"ZEBES":Nav.names[region],28,39,27,WHITE);
   tag(c,paused?"PAUSED":px<0?"STANDBY":String.format(Locale.ROOT,"%02d  /  %02d",px,py),213,37,18,paused?GOLD:ice);
   for(int i=0;i<4;i++)stroke(c,316+8*i,46,327+8*i,15,3,line);
   tag(c,"ENERGY",374,24,15,ice);
   for(int i=0;i<6;i++){box(c,374+17*i,33,13,12,i<(s&255)?(i<en/100?ice:blue):0xff132f59);edge(c,374+17*i,33,13,12,line);}
   text(c,px<0?"—":String.valueOf(en),516,43,34,WHITE);
   box(c,568,11,1,38,line);tag(c,"MISSILES",585,37,16,ice);
   text(c,px<0?"—":((s>>>16)&255)+" / "+(s>>>24),722,41,27,WHITE);
  }
  void project(){
   ax=18.5f*zoom;ay=14.65f*zoom;
   if(follow){xoff=px<0?0:(15.5f-px)*ax;yoff=py<0?0:(15.5f-py)*ay;}
   float mx=Math.max(0,ax*15-274),my=Math.max(0,ay*15-217);
   xoff=Math.max(-mx,Math.min(mx,xoff));yoff=Math.max(-my,Math.min(my,yoff));
   ox=296-15.5f*ax+xoff;oy=302-15.5f*ay+yoff;
  }
  boolean room(int x,int y){return x>=0&&x<32&&y>=0&&y<32&&(rooms.get(y*32+x)||seen.get(y*32+x));}
  boolean link(int x,int y,int dx,int dy){
   if(!room(x+dx,y+dy)||Nav.area(x,y)!=Nav.area(x+dx,y+dy))return false;
   if(dy==0)return true;
   return !(room(x-1,y)&&room(x-1,y+dy)||room(x+1,y)&&room(x+1,y+dy));
  }
  void tile(Canvas c,int i){
   int x=i%32,y=i/32;float l=ox+(x-.5f)*ax,t=oy+(y-.5f)*ay;
   if(l>581||t>530||l+ax<12||t+ay<74)return;
   int col=Nav.colors[Nav.area(x,y)],rgb=col&0xffffff;
   boolean lit=seen.get(i);
   boolean left=link(x,y,-1,0),right=link(x,y,1,0),up=link(x,y,0,-1),down=link(x,y,0,1);
   float d=1.4f*zoom,w=ax-(left?0:d)-(right?0:d),h=ay-(up?0:d)-(down?0:d);
   if(!left)l+=d;if(!up)t+=d;
   box(c,l,t,w+.25f,h+.25f,(lit?0xad000000:0x38000000)|rgb);
   int border=(lit?0xff000000:0xc5000000)|rgb;
   float z=Math.max(1.2f,zoom*.9f);
   if(!up)box(c,l,t,w,z,border);
   if(!down)box(c,l,t+h-z,w,z,border);
   if(!left)box(c,l,t,z,h,border);
   if(!right)box(c,l+w-z,t,z,h,border);
   if(zoom>=2){
    if(!down)for(int n=0;n<3;n++)box(c,l+n*w/3,t+h-z*2,w/6,z,0x66000000|rgb);
    if(up&&down)box(c,l+w*.24f,t+h*.43f,w*.52f,z,0x77000000|rgb);
   }
  }
  void pin(Canvas c,int i){
   float x=ox+Nav.x[i]*ax,y=oy+Nav.y[i]*ay;
   if(i==34)x-=ax*.31f;if(i==35)x+=ax*.31f;
   boolean got=nav.got.get(i),boss=Nav.boss(i);
   if(mode==2&&!got&&!boss)return;
   if(mode==0&&Nav.type[i]==10)return;
   int col=got?0xffbcf4ff:boss?0xffff5266:GOLD;
   float r=Math.min(12,4.8f*zoom);
   if(mode==1&&!got){
    float fs=Math.min(21,11*zoom);float width=fs*(i>=10?1.14f:.76f);
    box(c,x-width/2,y-fs*.56f,width,fs*1.13f,0xe0020812);
    text(c,String.valueOf(i),x,y+fs*.36f,fs,col);
   }else if(got){
    dot(c,x,y,r+1,ink);stroke(c,x-r*.65f,y,x-r*.15f,y+r*.5f,r*.36f,col);
    stroke(c,x-r*.16f,y+r*.51f,x+r*.72f,y-r*.54f,r*.36f,col);
   }else if(boss){
    box(c,x-r,y-r,r*2,r*2,ink);edge(c,x-r,y-r,r*2,r*2,col);
    text(c,"!",x,y+r*.68f,r*1.95f,col);
   }else{
    dot(c,x,y,r,ink);dot(c,x,y,r*.65f,col);
    if(Nav.type[i]==9)dot(c,x,y,r*.29f,ink);
   }
  }
  void chart(Canvas c){
   project();c.save();c.clipRect(12,74,580,530);box(c,12,74,568,456,0xff040f21);
   for(int j=0;j<=32;j++){
    int col=j%4==0?0xff112b4b:0xff0a1c34;
    box(c,ox+(j-.5f)*ax,74,1,456,col);box(c,12,oy+(j-.5f)*ay,568,1,col);
   }
   for(int i=0;i<1024;i++)if(rooms.get(i)||seen.get(i))tile(c,i);
   if(!rooms.isEmpty()||probe)for(int i=1;i<48;i++)pin(c,i);
   if(px>=0){
    float x=ox+px*ax,y=oy+py*ay;
    float r=Math.min(15,8*zoom);
    if(SystemClock.uptimeMillis()%900<540){dot(c,x,y,r+2,ink);dot(c,x,y,r,WHITE);dot(c,x,y,r*.64f,blue);}
    edge(c,x-r-2,y-r-2,2*r+4,2*r+4,WHITE);
   }else if(rooms.isEmpty())text(c,"Waiting for gameplay",296,305,22,MUTED);
   if(select>0){
    float x=ox+Nav.x[select]*ax,y=oy+Nav.y[select]*ay;
    edge(c,x-ax*.55f,y-ay*.56f,ax*1.1f,ay*1.12f,GOLD);
   }
   c.restore();edge(c,12,74,568,456,line);
   for(int a:new int[]{12,564})for(int b:new int[]{74,528})box(c,a,b,16,2,ice);
   tag(c,"SECTORS",598,92,16,TEAL);
   for(int i=0;i<5;i++){
    int y=111+i*25;
    box(c,599,y-9,13,10,Nav.colors[i]);tag(c,Nav.names[i],623,y+2,16,px>=0&&Nav.area(px,py)==i?WHITE:MUTED);
   }
   box(c,598,229,187,1,line);
   tag(c,"BOSSES",598,252,16,TEAL);
   for(int j=0;j<3;j++){
    int i=j==0?35:j==1?41:46,y=277+j*26;
    tag(c,Nav.label[i],598,y,18,WHITE);
    text(c,nav.got.get(i)?"DOWN":"—",762,y,16,nav.got.get(i)?ice:MUTED);
   }
   key(c,mode==0?"PINS":mode==1?"ROUTE  1–47":"COLLECTED",596,348,192,48,mode!=0);
   key(c,"−",596,409,90,51,false);key(c,"+",698,409,90,51,false);
   key(c,follow?"FOLLOWING":"CENTRE",596,473,192,54,follow);
   if(select>0){
    String status=Nav.type[select]==10?"Waypoint":Nav.boss(select)?(nav.got.get(select)?"Defeated":"No defeat recorded"):(nav.got.get(select)?"Collected":"Not recorded");
    box(c,22,480,548,40,0xf0051229);
    text(c,"#"+select+"   "+Nav.label[select]+"    /    "+status,296,507,20,WHITE);
   }
  }
  protected void onDraw(Canvas c){
   c.scale(getWidth()/800f,getHeight()/600f);int s=data[6];header(c,s);
   if(starting){text(c,hasPack?"Preparing HD graphics…":"Loading cartridge…",400,300,23,ice);postInvalidateDelayed(200);return;}
   if(tab==0)chart(c);
   else if(tab==1){
    tag(c,"SUIT  /  UPGRADES",34,112,23,ice);
    for(int i=0;i<8;i++){
     boolean on=px>=0&&(s&(256<<i))!=0;int x=30+378*(i%2),y=140+82*(i/2);
     box(c,x,y,360,68,on?0xff0b427a:deep);edge(c,x,y,360,68,on?blue:line);
     box(c,x,y,5,68,on?ice:line);tag(c,gears[i],x+22,y+43,23,on?WHITE:MUTED);
     text(c,on?"ON":"—",x+315,y+42,17,on?ice:MUTED);
    }
    text(c,"ENERGY TANKS   "+(px<0?"—":s&255),400,504,23,WHITE);
   }else{
    String status=probe?"DIAGNOSTIC":!hasPack?"STANDARD NES":data[134]!=0?"HD GRAPHICS ACTIVE":"HD LOADED • WAITING FOR ART";
    text(c,status+"     /     "+data[7]+" × "+data[8],400,98,21,ice);
    text(c,hasPack?hdSummary:"Atlas Dual 0.4",400,130,17,WHITE);
    key(c,paused?"Resume":"Pause",24,153,752,56,false);
    key(c,"Quick save",24,235,370,56,false);key(c,"Quick load",406,235,370,56,false);
    key(c,"Return to launcher",24,318,752,56,false);
    text(c,"A   Jump      B   Fire      Select   Missiles",400,425,21,WHITE);
    text(c,"L1   Pause      R1   Next tab",400,463,21,ice);
    text(c,"One manual slot • Save before leaving",400,510,19,MUTED);
   }
   for(int i=0;i<3;i++)key(c,tabs[i],12+261*i,541,253,50,tab==i);
   if(SystemClock.uptimeMillis()<until){box(c,16,76,559,46,0xf0143153);text(c,message,296,106,20,GOLD);}
   postInvalidateDelayed(180);
  }
  void pickPin(float x,float y){
   float best=24*24;int found=0;
   for(int i=1;i<48;i++){
    if(mode==2&&!nav.got.get(i)&&!Nav.boss(i)||mode==0&&Nav.type[i]==10)continue;
    float dx=ox+Nav.x[i]*ax-x+(i==34?-.31f*ax:i==35?.31f*ax:0),dy=oy+Nav.y[i]*ay-y;
    if(dx*dx+dy*dy<best){found=i;best=dx*dx+dy*dy;}
   }
   select=found==select?0:found;
  }
  public boolean onTouchEvent(MotionEvent e){
   if(starting)return true;
   float x=e.getX()*800/getWidth(),y=e.getY()*600/getHeight();
   switch(e.getActionMasked()){
    case 0:fx=tx=x;fy=ty=y;drag=false;return true;
    case 2:if(Math.abs(x-fx)+Math.abs(y-fy)>9)drag=true;
     if(drag&&tab==0&&fx<580&&fy>74&&fy<530){follow=false;xoff+=x-tx;yoff+=y-ty;select=0;}tx=x;ty=y;break;
    case 1:if(drag)break;
     if(y>=541&&x>=12&&x<788){tab=(int)(x-12)/261;confirm=0;}
     else if(tab==0&&x>=596){
      if(y>=348&&y<=396){mode=(mode+1)%3;select=0;flash(mode==0?"Gold • pickup   /   Tick • collected":mode==1?"Route numbers • tap a marker for details":"Collected items and bosses");}
      if(y>=409&&y<=460){float old=zoom;zoom=Math.min(5,Math.max(1,zoom+(x<692?-1:1)));xoff*=zoom/old;yoff*=zoom/old;}
      if(y>=473&&y<=527){follow=true;select=0;}
     }else if(tab==0&&x<580&&y>=74&&y<530)pickPin(x,y);
     else if(tab==2){
      if(y>=153&&y<=209)paused=!paused;
      if(y>=235&&y<=291){
       if(x<400)command=1;
       else if(SystemClock.uptimeMillis()<confirm){command=2;confirm=0;}else{flash("Tap Quick load again to restore");confirm=until;}
      }
      if(y>=318&&y<=374)quit=true;
     }break;
   }
   invalidate();return true;
  }
 }
}
