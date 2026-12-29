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
 Launcher launcher;
 final Bindings bindings=new Bindings();
 int capture=-1;
 volatile int underruns;
 boolean autoFollow=true;
 void saveKeys(){
  SharedPreferences.Editor edit=getSharedPreferences("controller",0).edit();
  for(int i=0;i<bindings.keys.length;i++)edit.putInt("k"+i,bindings.keys[i]);
  edit.apply();capture=-1;pad=stick=0;
 }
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
  SharedPreferences prefs=getSharedPreferences("controller",0);
  for(int i=0;i<bindings.keys.length;i++)bindings.bind(i,prefs.getInt("k"+i,Bindings.defaults[i]));
  autoFollow=prefs.getBoolean("follow",true);
  dm.registerDisplayListener(this,null);menu(lastRun());
 }
 // Store a few checkpoints only, never a frame-by-frame log.
 void checkpoint(String stageName){
  getSharedPreferences("launch",MODE_PRIVATE).edit().putString("phase",stageName).apply();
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
 void menu(String note){
  profile=null;dismiss();stage=null;board=null;worker=null;busy=false;output=null;capture=-1;
  launcher=new Launcher();launcher.note=note;setContentView(launcher);hide(getWindow());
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
  busy=true;launcher.note="Importing into private storage…";launcher.invalidate();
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
  launcher=null;capture=-1;underruns=0;probe=test;run=test?new File(home,"diagnostic"):home;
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
  capture=-1;dismiss();if(board!=null&&board.getParent()==stage)stage.removeView(board);
  for(Display d:dm.getDisplays()){
   if(d.getDisplayId()==getWindowManager().getDefaultDisplay().getDisplayId()||d.getState()==Display.STATE_OFF)continue;
   if(d.getName().toLowerCase(Locale.ROOT).contains("virtual"))continue;
   try{
    second=new Presentation(this,d){public boolean dispatchKeyEvent(KeyEvent e){return Main.this.dispatchKeyEvent(e)||super.dispatchKeyEvent(e);}};
    board=new Board(second.getContext());second.setContentView(board);second.show();hide(second.getWindow());return;
   }catch(RuntimeException ex){dismiss();}
  }
  board=new Board(this);stage.addView(board,new FrameLayout.LayoutParams(dp(280),dp(215),Gravity.RIGHT|Gravity.BOTTOM));
  board.setVisibility(View.GONE);Toast.makeText(this,"Single display • "+bindings.label(5)+" shows the panel",Toast.LENGTH_LONG).show();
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
   int min=AudioTrack.getMinBufferSize(rate,AudioFormat.CHANNEL_OUT_STEREO,AudioFormat.ENCODING_PCM_16BIT);
   if(min<=0)throw new IOException("Audio format unavailable");
   int bytes=Math.max(min*2,rate*4/12);
   audio=new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).build())
    .setAudioFormat(new AudioFormat.Builder().setSampleRate(rate).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
     .setEncoding(AudioFormat.ENCODING_PCM_16BIT).build()).setBufferSizeInBytes(bytes).setTransferMode(AudioTrack.MODE_STREAM).build();
   android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_AUDIO);
   short[] buf=new short[32768];int tick=0,old=-1,queued=0;
   int prime=Math.min(rate/20,audio.getBufferSizeInFrames()/2);
   boolean playing=false;
   while(!quit){
    if(command!=0){
     boolean load=command==2;command=0;if(load){audio.pause();audio.flush();playing=false;queued=0;}
     boolean ok=slot(load);
     runOnUiThread(()->{if(ok&&load){nav.clear();px=py=-1;}flash(ok?(load?"State restored":"State saved"):"State unavailable");});
    }
    if(old!=generation){old=generation;surface(output);}
    if(paused||!active||output==null){if(playing||queued>=0){audio.pause();audio.flush();playing=false;queued=-1;}
     Thread.sleep(20);continue;}
    if(queued<0)queued=0;
    if(tick==0||tick==1||tick==30||tick==120||tick==600)
     checkpoint((hasPack?"HD":"NES")+(tick==0?" first frame":" after "+tick+" frames"));
    int[] v=tick++%4==0?new int[135]:null;int n=frame(pad|stick,buf,v);
    // Prime before play. Blocking writes follow the device clock and absorb frame jitter.
    for(int pos=0;pos<n&&!quit;){
     int amount=playing?n-pos:Math.min(n-pos,2*(prime-queued));
     if(amount>0){
      int wrote=audio.write(buf,pos,amount,playing?AudioTrack.WRITE_BLOCKING:AudioTrack.WRITE_NON_BLOCKING);
      if(wrote==0&&!playing){audio.play();playing=true;continue;}
      if(wrote<=0)throw new IOException("Audio stream interrupted ("+wrote+")");
      pos+=wrote;if(!playing)queued+=wrote/2;
     }
     if(!playing&&queued>=prime){audio.play();playing=true;}
    }
    if(n==0)LockSupport.parkNanos(16639267L);
    if(v!=null){
     int count=audio.getUnderrunCount();
     if(playing&&count>underruns){
      // A slow frame drained the stream. Keep queued samples and rebuild the safety margin.
      audio.pause();playing=false;queued=0;
     }
     underruns=count;runOnUiThread(()->update(v));
    }
   }
  }catch(Exception e){outcome=e.toString();}
  finally{if(audio!=null)audio.release();surface(null);if(loaded)closeCore();checkpoint("");}
  String note=outcome;runOnUiThread(()->{if(profile!=null&&!seen.isEmpty())getSharedPreferences("maps",0).edit().putString(profile,android.util.Base64.encodeToString(seen.toByteArray(),2)).apply();
  if(!isDestroyed())menu(note);});
 }
 public void onBackPressed(){
  if(capture>=0){capture=-1;if(board!=null)board.invalidate();if(launcher!=null)launcher.invalidate();}
  else if(stage!=null)quit=true;
  else if(launcher!=null&&launcher.edit){launcher.edit=false;launcher.invalidate();}
  else if(!busy)super.onBackPressed();
 }
 public boolean dispatchKeyEvent(KeyEvent e){
  int code=e.getKeyCode();boolean down=e.getAction()==KeyEvent.ACTION_DOWN,first=down&&e.getRepeatCount()==0;
  if(code==4){if(first)onBackPressed();return true;}
  if(capture>=0){
   if(first&&bindings.bind(capture,code)){saveKeys();if(board!=null)board.invalidate();if(launcher!=null)launcher.invalidate();}
   return true;
  }
  if(stage==null){
   if(launcher!=null&&launcher.keyPress(code,first))return true;
   return super.dispatchKeyEvent(e);
  }
  int action=bindings.find(code),mask=Bindings.bit(action);
  if(code>=19&&code<=22)mask=16<<(code-19);
  if(mask!=0){pad=down?pad|mask:pad&~mask;return true;}
  if(action<0)return super.dispatchKeyEvent(e);
  if(first&&board!=null){
   if(action==4)paused=!paused;
   if(action==5){
    if(second==null&&board.getVisibility()!=0)board.setVisibility(0);
    else if(second==null&&board.tab==3){board.tab=0;board.setVisibility(8);}
    else board.tab=(board.tab+1)%4;
   }
   if(action==6){board.tab=0;board.setVisibility(0);board.tracking(!board.follow);}
   board.invalidate();
  }
  return true;
 }
 public boolean onGenericMotionEvent(MotionEvent e){
  if(!e.isFromSource(InputDevice.SOURCE_JOYSTICK))return super.onGenericMotionEvent(e);
  if(capture>=0)return true;
  float x=e.getAxisValue(15)+e.getAxisValue(0),y=e.getAxisValue(16)+e.getAxisValue(1);
  if(stage==null){
   int direction=y<-.6f?19:y>.6f?20:x<-.6f?21:x>.6f?22:0;
   if(launcher!=null&&direction!=0&&stick!=direction)launcher.keyPress(direction,true);
   stick=direction;return true;
  }
  stick=(x<-.5?64:x>.5?128:0)|(y<-.5?16:y>.5?32:0);return true;
 }
 final Nav nav=new Nav();
 class Board extends View {
  final int ink=0xff030b1b,ice=0xff8edaff,blue=0xff188bff,line=0xff205084,deep=0xff0a2040;
  final Paint p=new Paint(3);
  final Typeface face=Typeface.create("sans-serif-condensed",1);
  int tab,select,mode;
  float zoom=autoFollow?2.5f:1,xoff,yoff,tx,ty,fx,fy;
  boolean drag,follow=autoFollow;
  long confirm;
  float ax,ay,ox,oy;
  final String[] tabs={"MAP","SUIT","CONTROLS","SYSTEM"};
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
  void tracking(boolean value){
   follow=autoFollow=value;zoom=value?2.5f:1;select=0;xoff=yoff=0;
   getSharedPreferences("controller",0).edit().putBoolean("follow",value).apply();invalidate();
  }
  void project(){
   ax=17.5f*zoom;ay=14f*zoom;
   if(follow){xoff=px<0?0:(15.5f-px)*ax;yoff=py<0?0:(15.5f-py)*ay;}
   float mx=Math.max(0,ax*16-284),my=Math.max(0,ay*16-228);
   if(!follow){xoff=Math.max(-mx,Math.min(mx,xoff));yoff=Math.max(-my,Math.min(my,yoff));}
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
    if(follow){edge(c,x-r-7,y-r-7,2*r+14,2*r+14,TEAL);}
    if(follow||SystemClock.uptimeMillis()%900<540){dot(c,x,y,r+2,ink);dot(c,x,y,r,WHITE);dot(c,x,y,r*.64f,blue);}
    edge(c,x-r-2,y-r-2,2*r+4,2*r+4,WHITE);
   }else if(rooms.isEmpty())text(c,"Waiting for gameplay",296,305,22,MUTED);
   if(select>0){
    float x=ox+Nav.x[select]*ax,y=oy+Nav.y[select]*ay;
    edge(c,x-ax*.55f,y-ay*.56f,ax*1.1f,ay*1.12f,GOLD);
   }
   c.restore();edge(c,12,74,568,456,line);
   for(int a:new int[]{12,564})for(int b:new int[]{74,528})box(c,a,b,16,2,ice);
   tag(c,follow?"TRACKING  /  ON":"SECTORS",598,92,16,TEAL);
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
   key(c,follow?"WORLD MAP":"FOLLOW ME",596,473,192,54,follow);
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
   else if(tab==1)suit(c,px<0?0:s);
   else if(tab==2)controls(c,-1);
   else{
    String status=probe?"DIAGNOSTIC":!hasPack?"STANDARD NES":data[134]!=0?"HD GRAPHICS ACTIVE":"HD LOADED • WAITING FOR ART";
    text(c,status+"     /     "+data[7]+" × "+data[8],400,98,21,ice);
    text(c,hasPack?hdSummary:"Atlas Dual 0.5",400,130,17,WHITE);
    key(c,paused?"Resume":"Pause",24,153,752,56,false);
    key(c,"Quick save",24,235,370,56,false);key(c,"Quick load",406,235,370,56,false);
    key(c,"Return to launcher",24,318,752,56,false);
    text(c,"Audio underruns   "+underruns,400,425,21,underruns>0?GOLD:WHITE);
    text(c,bindings.label(4)+"   Pause      "+bindings.label(5)+"   Next tab",400,463,21,ice);
    text(c,"One manual slot • Save before leaving",400,510,19,MUTED);
   }
   for(int i=0;i<4;i++)key(c,tabs[i],12+195*i,541,190,50,tab==i);
   if(tab!=2&&SystemClock.uptimeMillis()<until){box(c,16,76,559,46,0xf0143153);text(c,message,296,106,20,GOLD);}
   postInvalidateDelayed(180);
  }
  void controlAction(int i){
   if(capture>=0){capture=-1;}
   else if(i==7){bindings.keys=Bindings.defaults.clone();saveKeys();}
   else if(i>=0&&i<7){capture=i;pad=stick=0;if(stage!=null)paused=true;}
   invalidate();
  }
  void controlTouch(float x,float y){
   if(x>=416&&x<=776&&y>=86&&y<502&&((y-86)%52)<47)controlAction((int)(y-86)/52);
   else if(capture>=0){capture=-1;invalidate();}
  }
  void cap(Canvas c,int code,int x,int y){
   boolean glow=bindings.find(code)>=0;
   dot(c,x,y,21,glow?TEAL:line);dot(c,x,y,19,deep);
   text(c,Bindings.name(code),x,y+6,16,glow?WHITE:MUTED);
  }
  void controls(Canvas c,int focus){
   tag(c,"THOR   /   GAMEPAD",27,107,21,ice);
   box(c,26,167,364,175,deep);edge(c,26,167,364,175,line);
   box(c,130,179,139,151,ink);edge(c,130,179,139,151,blue);
   for(int i=0;i<6;i++)box(c,151+i*18,254,9,14,0xff143e67);
   text(c,"ATLAS",200,243,23,ice);
   cap(c,102,55,147);cap(c,104,105,147);cap(c,105,307,147);cap(c,103,357,147);
   cap(c,106,77,215);cap(c,107,331,308);
   cap(c,100,294,220);cap(c,99,331,184);cap(c,96,368,220);cap(c,97,331,256);
   box(c,66,263,21,64,line);box(c,45,284,63,21,line);dot(c,77,295,7,ice);
   text(c,"D-pad  /  Left stick     Move",207,382,19,WHITE);
   text(c,capture<0?"Choose an action":"Press a new button",207,432,23,capture<0?ice:GOLD);
   text(c,capture<0?"Used buttons swap assignments":"Back to cancel",207,463,16,MUTED);
   text(c,stage!=null&&paused?"Paused  /  Resume in System":"Changes save automatically",207,502,16,TEAL);
   for(int i=0;i<8;i++){
    int y=86+i*52;boolean hit=capture==i||(capture<0&&focus==i);
    box(c,416,y,360,46,hit?0xff094e92:deep);edge(c,416,y,360,46,hit?ice:line);
    tag(c,i==7?"Restore defaults":Bindings.actions[i],432,y+30,20,i==7?GOLD:WHITE);
    if(i!=7){box(c,674,y+6,90,34,ink);text(c,capture==i?"…":bindings.label(i),719,y+29,18,hit?GOLD:ice);}
   }
  }
  // A segmented diagnostic mannequin drawn from original geometry.
  void plate(Canvas c,int col,float... pts){
   Path path=new Path();path.moveTo(pts[0],pts[1]);
   for(int i=2;i<pts.length;i+=2)path.lineTo(pts[i],pts[i+1]);
   path.close();p.setColor(col);c.drawPath(path,p);p.setStyle(Paint.Style.STROKE);
   p.setColor(ice);p.setStrokeWidth(1.3f);c.drawPath(path,p);p.setStyle(Paint.Style.FILL);p.setStrokeWidth(1);
  }
  void suit(Canvas c,int s){
   int armour=(s&0x2000)!=0?0xff986224:0xff15599a;
   for(int i=0;i<3;i++){p.setStyle(Paint.Style.STROKE);dot(c,400,294,86+19*i,line);p.setStyle(Paint.Style.FILL);}
   for(int y=125;y<=472;y+=11)box(c,395,y,10,1,line);
   for(int side:new int[]{-1,1}){
    c.save();c.translate(400,0);c.scale(side,1);
    plate(c,armour,6,302,37,295,47,350,22,375,11,359);
    plate(c,deep,22,378,45,363,56,431,71,449,27,449);
    plate(c,armour,27,386,47,373,53,421,35,428);
    plate(c,armour,39,204,66,199,80,219,67,250,48,232);
    plate(c,deep,56,245,72,253,89,306,71,328,59,310);
    stroke(c,71,261,80,299,4,TEAL);
    plate(c,armour,3,193,37,198,51,222,24,269,3,251);
    c.restore();
   }
   plate(c,deep,372,264,400,255,428,264,436,296,400,320,364,296);
   plate(c,armour,376,148,389,133,411,133,424,148,420,181,400,197,380,181);
   plate(c,ink,378,151,422,151,414,171,386,171);
   box(c,386,157,27,5,0xff78ffed);
   dot(c,400,228,15,ink);dot(c,400,228,9,TEAL);dot(c,400,228,5,WHITE);
   text(c,"SUIT  SCAN",400,103,18,ice);
   text(c,px<0?"STANDBY":"ONLINE",400,487,16,px<0?MUTED:TEAL);
   group(c,"WEAPONS",20,107,s,new int[]{2,6,7,0});
   group(c,"SUIT",548,107,s,new int[]{5});
   group(c,"MOVEMENT",548,260,s,new int[]{4,1,3});
   if((s>>>24)>0)chip(c,20,350,"Missiles",s>>>24);
   if((s&255)>0)chip(c,20,403,"Energy tanks",s&255);
   if(s==0)text(c,px<0?"Waiting for gameplay":"No upgrades collected",400,523,18,MUTED);
  }
  void chip(Canvas c,int x,int y,String name,int count){
   box(c,x,y,232,43,deep);edge(c,x,y,232,43,line);box(c,x,y,4,43,TEAL);
   tag(c,name,x+15,y+28,20,WHITE);text(c,count>0?""+count:"✓",x+203,y+28,19,ice);
  }
  void group(Canvas c,String title,int x,int y,int s,int[] items){
   tag(c,title,x,y,19,ice);box(c,x,y+10,232,1,line);box(c,x,y+9,32,3,blue);
   for(int id:items)if((s&(256<<id))!=0){chip(c,x,y+21,gears[id],0);y+=51;}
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
     if(y>=541&&x>=12&&x<788){tab=(int)(x-12)/195;capture=-1;confirm=0;}
     else if(tab==0&&x>=596){
      if(y>=348&&y<=396){mode=(mode+1)%3;select=0;flash(mode==0?"Gold • pickup   /   Tick • collected":mode==1?"Route numbers • tap a marker for details":"Collected items and bosses");}
      if(y>=409&&y<=460){float old=zoom;zoom=Math.min(5,Math.max(1,zoom+(x<692?-1:1)));xoff*=zoom/old;yoff*=zoom/old;}
      if(y>=473&&y<=527)tracking(!follow);
     }else if(tab==0&&x<580&&y>=74&&y<530)pickPin(x,y);
     else if(tab==2)controlTouch(x,y);
     else if(tab==3){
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
 class Launcher extends Board {
  final boolean rom=new File(home,"Game.nes").isFile(),pack=new File(home,"HdPacks/Game/hires.txt").isFile();
  final String[] options={rom?(pack?"Launch HD":"Launch NES"):"Select NES cartridge","Import NES","Import HD ZIP","Controls","Test displays",pack&&rom?"Play without HD":"Setup guide"};
  int index,row;boolean edit;String note="";
  float scale,left,top;
  Launcher(){super(Main.this);setFocusable(true);setFocusableInTouchMode(true);}
  void choose(int i){
   if(busy)return;
   index=i;
   switch(i){
    case 0:if(rom){plain=false;launch(false);}else pick(1);break;
    case 1:pick(1);break;
    case 2:pick(2);break;
    case 3:edit=true;break;
    case 4:launch(true);break;
    case 5:if(pack&&rom){plain=true;launch(false);}else note="Import your original US .nes file, then select the HD ZIP containing hires.txt.";break;
   }
   invalidate();
  }
  boolean keyPress(int code,boolean first){
   if(code!=96&&code!=97&&code!=66&&code!=23&&code!=108&&(code<19||code>22))return false;
   if(!first||busy)return true;
   if(code==97){if(edit)edit=false;}
   else if(code>=19&&code<=22){
    if(edit)row=(row+(code==19||code==21?7:1))%8;
    else if(code==19)index=index==0?5:index<=2?0:index-2;
    else if(code==20)index=index==0?1:index>=4?0:Math.min(5,index+2);
    else index=(index+(code==21?5:1))%6;
   }else if(edit)controlAction(row);else choose(index);
   invalidate();return true;
  }
  void card(Canvas c,int i,int x,int y,int w,int h){
   boolean active=index==i;
   int border=active?0xff79edff:0xff235685;
   box(c,x,y,w,h,active?0xff0c528b:0xee0b203b);edge(c,x,y,w,h,border);
   box(c,x,y,active?6:2,h,border);box(c,x+w-26,y+h-3,26,3,border);
   if(i==0){
    tag(c,options[i],x+27,y+44,31,WHITE);tag(c,rom?"01   /   START MISSION":"01   /   FIRST LAUNCH",x+29,y+70,15,ice);
    plate(c,ice,x+w-54,y+28,x+w-31,y+45,x+w-54,y+62);
   }else{
    tag(c,"0"+(i+1),x+16,y+37,14,active?WHITE:TEAL);
    tag(c,options[i],x+48,y+38,20,WHITE);
   }
  }
  void sky(Canvas c){
   p.setShader(new RadialGradient(268,325,540,0xff104777,0xff020817,Shader.TileMode.CLAMP));
   box(c,0,0,1280,720,WHITE);p.setShader(null);
   Random r=new Random(51);
   for(int i=0;i<420;i++)dot(c,r.nextInt(1280),r.nextInt(720),i%31==0?1.9f:.8f,i%4==0?WHITE:0x9997dffa);
   c.save();c.translate(268,588);c.rotate(-17);
   for(int i=0;i<5;i++){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(i==0?3:1);dot(c,0,0,214+9*i,i==0?TEAL:0x553384ba);}
   p.setStrokeWidth(1);p.setStyle(Paint.Style.FILL);
   p.setShader(new RadialGradient(-10,65,272,new int[]{0xff020615,0xff061833,0xff104e83,0xff39b6f8,0xffdeffff},new float[]{0,.65f,.90f,.975f,1},Shader.TileMode.CLAMP));
   dot(c,0,0,208,WHITE);p.setShader(null);
   for(int i=0;i<80;i++){float y=-198+r.nextInt(306);float w=(float)Math.sqrt(208*208-y*y);
    float x=-w+r.nextFloat()*w*1.2f;box(c,x,y,w*r.nextFloat()*.68f,1+r.nextInt(4),0x185ad3ff);}
   dot(c,0,-234,6,GOLD);dot(c,0,-234,3,WHITE);c.restore();
   p.setShader(new LinearGradient(0,380,0,657,0x00000816,0xff020817,Shader.TileMode.CLAMP));
   box(c,0,380,1280,340,WHITE);p.setShader(null);
  }
  protected void onDraw(Canvas c){
   scale=Math.min(getWidth()/1280f,getHeight()/720f);left=(getWidth()-1280*scale)/2;top=(getHeight()-720*scale)/2;
   c.translate(left,top);c.scale(scale,scale);sky(c);
   if(edit){
    box(c,0,0,1280,720,0xd0020816);c.translate(160,0);c.scale(1.2f,1.2f);
    controls(c,row);key(c,"‹   BACK TO LAUNCHER",26,532,750,52,false);return;
   }
   box(c,50,46,7,19,TEAL);tag(c,"A T L A S     /     T H O R     +     D U A L   S C R E E N",70,62,16,ice);
   tag(c,"BUILD   0.5",1118,62,17,MUTED);box(c,50,86,1180,1,line);
   tag(c,"O R B I T A L     S U R V E Y",71,181,17,TEAL);
   p.setTextSkewX(-.16f);tag(c,"ATLAS",56,283,114,WHITE);tag(c,"DUAL",67,349,62,ice);p.setTextSkewX(0);
   box(c,71,371,89,5,GOLD);box(c,166,371,23,5,TEAL);
   tag(c,"Z E B E S    /    0 1",71,558,16,ice);
   tag(c,"MISSION  SELECT",642,165,25,WHITE);
   for(int i=0;i<2;i++){
    boolean ok=i==0?rom:pack;int x=990+i*127;dot(c,x,157,5,ok?0xff65f8d2:MUTED);
    tag(c,(i==0?"NES":"HD")+(ok?"  OK":"  —"),x+13,163,16,ok?ice:MUTED);
   }
   card(c,0,640,194,574,90);
   for(int i=1;i<=4;i++)card(c,i,640+((i-1)%2)*294,300+((i-1)/2)*76,280,60);
   card(c,5,640,452,574,60);
   tag(c,"D-pad   Navigate           A   Select           B   Return",642,557,18,MUTED);
   box(c,50,606,1180,1,line);
   String msg=note.isEmpty()?"Import a cartridge and optional HD pack. Back returns here during play.":note;
   p.setTextSize(20);int split=p.breakText(msg,true,1140,null);
   tag(c,msg.substring(0,split),60,648,20,note.isEmpty()?ice:GOLD);
   if(split<msg.length())tag(c,msg.substring(split,Math.min(msg.length(),split+p.breakText(msg.substring(split),true,1140,null))),60,676,20,GOLD);
  }
  public boolean onTouchEvent(MotionEvent e){
   if(busy||scale<=0||e.getActionMasked()!=MotionEvent.ACTION_UP)return true;
   float x=(e.getX()-left)/scale,y=(e.getY()-top)/scale;
   if(edit){
    if(y>=638){capture=-1;edit=false;invalidate();}
    else controlTouch((x-160)/1.2f,y/1.2f);
   }else if(x>=640&&x<=1214){
    if(y>=194&&y<=284)choose(0);
    else if(y>=300&&y<436&&(y-300)%76<=60&&(x<=920||x>=934))choose(1+(int)((y-300)/76)*2+(x>=934?1:0));
    else if(y>=452&&y<=512)choose(5);
   }
   return true;
  }
 }
}
