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
 static native int frame(int keys,short[] sound,int[] stats,boolean wide);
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
 Bitmap[] art=new Bitmap[3];
 // Load only optional UI layers from the installed pack. Never modify the gameplay files.
 class PackArt {
  final Bitmap planet,logo,power,varia,glow,letters,panel;
  final Bitmap[] badges=new Bitmap[10];
  Bitmap layer(String name,int x,int y,int w,int h){
   File f=new File(home,"HdPacks/Game/"+name+".png");
   if(!f.isFile()||f.length()>4194304)return null;
   try{
    BitmapFactory.Options o=new BitmapFactory.Options();o.inJustDecodeBounds=true;
    BitmapFactory.decodeFile(f.getPath(),o);
    if(w==112){
     if(o.outWidth!=112||o.outHeight!=16)return null;
    }else{
    boolean font=name.equals("Letters");
    if(o.outWidth!=(font?256:512)||o.outHeight!=(font?256:480))return null;
    }
    o.inJustDecodeBounds=false;
    Bitmap b=BitmapFactory.decodeFile(f.getPath(),o);
    return b==null?null:Bitmap.createBitmap(b,x,y,w,h);
   }catch(RuntimeException ignored){return null;}
  }
  PackArt(){
   planet=layer("mmtitle",0,147,512,288);
   logo=layer("mmtitletext5",80,124,372,98);
   power=layer("PauseScreenPower",374,95,114,192);
   varia=layer("PauseScreenVaria",374,95,114,192);
   glow=layer("PauseScreenSamusGlow5",374,95,114,192);
   panel=layer("PauseScreenMenu",370,85,122,206);
   String[] names={"Bombs","HighJump","LongBeam","ScrewAttack","MorphBall","VariaSuit","WaveBeam","IceBeam","Missiles","EnergyTanks"};
   for(int i=0;i<names.length;i++)badges[i]=layer("PauseScreen"+names[i],0,0,112,6);
   letters=layer("Letters",0,0,256,48);
  }
 }
 PackArt graphics;
 Bitmap picture(int i){
  if(art[i]!=null)return art[i];
  return i==0?graphics.planet:i==1?graphics.power:graphics.varia;
 }

 boolean introduced;
 File imageFile(int i){return new File(home,"display"+i+".img");}
 Bitmap readImage(File file,int i){
  BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;
  BitmapFactory.decodeFile(file.getPath(),opt);
  if(opt.outWidth<1||opt.outHeight<1||opt.outWidth>16384||opt.outHeight>16384)return null;
  int limit=i==0?2048:1024;
  opt.inSampleSize=1;
  while(Math.max(opt.outWidth,opt.outHeight)/opt.inSampleSize>limit)opt.inSampleSize*=2;
  opt.inJustDecodeBounds=false;return BitmapFactory.decodeFile(file.getPath(),opt);
 }
 void clearImages(){
  for(int i=0;i<3;i++)if(!imageFile(i).exists()||imageFile(i).delete())art[i]=null;
  menu("Using pack artwork where available.");
 }

 final Bindings bindings=new Bindings();
 int capture=-1;
 volatile int underruns;
 boolean autoFollow=true;
 volatile boolean wideMode;
 SurfaceView gameView;
 boolean wideOutput;
 void fitGame(){
  if(stage==null||gameView==null||stage.getHeight()==0)return;
  int a=wideOutput?16:4,b=wideOutput?9:3;
  int width=Math.min(stage.getWidth(),stage.getHeight()*a/b);
  ViewGroup.LayoutParams lp=gameView.getLayoutParams();
  if(lp.width!=width||lp.height!=width*b/a){lp.width=width;lp.height=width*b/a;gameView.setLayoutParams(lp);}
 }
 void saveKeys(){
  SharedPreferences.Editor edit=getSharedPreferences("controller",0).edit();
  for(int i=0;i<bindings.keys.length;i++)edit.putInt("k"+i,bindings.keys[i]);
  edit.apply();capture=-1;pad=stick=0;
 }
 String message="";
 long until;
 int[] data=new int[137];
 BitSet seen=new BitSet(1024);
 int px=-1,py=-1;
 int dp(int x){return (int)(getResources().getDisplayMetrics().density*x);}
 void hide(Window w){w.getDecorView().setSystemUiVisibility(5894);}
 public void onCreate(Bundle b){
  super.onCreate(b);home=getFilesDir();dm=getSystemService(DisplayManager.class);
  getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
  SharedPreferences prefs=getSharedPreferences("controller",0);
  for(int i=0;i<bindings.keys.length;i++)bindings.bind(i,prefs.getInt("k"+i,Bindings.defaults[i]));
  wideMode=prefs.getBoolean("wide9",false);
  autoFollow=prefs.getBoolean("follow",true);
  for(int i=0;i<3;i++)if(imageFile(i).isFile())art[i]=readImage(imageFile(i),i);
  graphics=new PackArt();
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
  gameView=null;profile=null;dismiss();stage=null;board=null;worker=null;busy=false;output=null;capture=-1;
  launcher=new Launcher();launcher.note=note;setContentView(launcher);hide(getWindow());
 }
 void pick(int type){startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType(type>=3?"image/*":"*/*"),type);}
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
    }else if(type>=3&&type<=5){
     int i=type-3;File f=new File(home,"image.tmp");
     try{
      copy(src,f,24L*1024*1024);
      Bitmap bitmap=readImage(f,i);
      if(bitmap==null)throw new IOException("Choose a PNG, JPEG or WebP image.");
      install(f,imageFile(i));
      runOnUiThread(()->{art[i]=bitmap;if(i==0)introduced=false;menu("Artwork saved on this device.");});
     }finally{f.delete();}
     return;
    }else{
     unpack(src);
     PackArt updated=new PackArt();
     runOnUiThread(()->{graphics=updated;introduced=updated.planet==null;menu("HD pack installed. Press Start to continue.");});
     return;
    }
    runOnUiThread(()->menu("ROM imported."));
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
  hdSummary="";hasPack=false;starting=true;nav.clear();quit=paused=false;pad=stick=command=0;px=py=-1;seen.clear();data=new int[137];message="";until=0;
  stage=new FrameLayout(this);stage.setBackgroundColor(Color.BLACK);setContentView(stage);
  wideOutput=false;SurfaceView v=gameView=new SurfaceView(this);v.getHolder().addCallback(new SurfaceHolder.Callback(){
   public void surfaceCreated(SurfaceHolder h){output=h.getSurface();generation++;}
   public void surfaceChanged(SurfaceHolder h,int f,int w,int ht){output=h.getSurface();generation++;}
   public void surfaceDestroyed(SurfaceHolder h){output=null;generation++;}
  });
  stage.addView(v,new FrameLayout.LayoutParams(-2,-1,Gravity.CENTER));
  stage.addOnLayoutChangeListener((obj,l,t,r,b,ol,ot,or,ob)->{
   fitGame();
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
  boolean out=v[7]==684&&v[8]==480;if(wideOutput!=out){wideOutput=out;fitGame();}
  if(data[7]==0&&v[7]>0&&v[7]<=256&&new File(run,"HdPacks/Game/hires.txt").exists())flash("Standard resolution • check pack");
  if(v[0]==0&&(v[1]==3||v[1]==5)&&v[2]<32&&v[3]<32&&v[9]!=255&&v[10]!=255){
   data=v;px=v[2];py=v[3];seen.set(py*32+px);nav.read(v);
  }else{data[7]=v[7];data[8]=v[8];data[134]=v[134];data[135]=v[135];data[136]=v[136];}
  if(board!=null)board.invalidate();
 }
 // Keep discovery data with the manual state, never with a different run of the same ROM.
 void discoverySlot(boolean load){
  SharedPreferences prefs=getSharedPreferences("discovery8",0);
  if(!load){
   prefs.edit().putString(profile,android.util.Base64.encodeToString(seen.toByteArray(),2))
    .putInt(profile+".beams",nav.abilities&192)
    .putString(profile+".locations",android.util.Base64.encodeToString(nav.acquired.toByteArray(),2)).apply();
   return;
  }
  nav.clear();seen.clear();px=py=-1;data=new int[137];
  if(board!=null)board.select=0;
  seen.or(BitSet.valueOf(android.util.Base64.decode(prefs.getString(profile,""),2)));
  nav.abilities=prefs.getInt(profile+".beams",0);
  nav.acquired.or(BitSet.valueOf(android.util.Base64.decode(prefs.getString(profile+".locations",""),2)));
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
     runOnUiThread(()->{if(ok)discoverySlot(load);flash(ok?(load?"State restored":"State saved"):"State unavailable");});
    }
    if(old!=generation){old=generation;surface(output);}
    if(paused||!active||output==null){if(playing||queued>=0){audio.pause();audio.flush();playing=false;queued=-1;}
     Thread.sleep(20);continue;}
    if(queued<0)queued=0;
    if(tick==0||tick==1||tick==30||tick==120||tick==600)
     checkpoint((hasPack?"HD":"NES")+(tick==0?" first frame":" after "+tick+" frames"));
    int[] v=tick++%4==0?new int[137]:null;int n=frame(pad|stick,buf,v,wideMode&&hasPack&&!probe);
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
  String note=outcome;runOnUiThread(()->{
  if(!isDestroyed())menu(note);});
 }
 public void onBackPressed(){
  if(capture>=0){capture=-1;if(board!=null)board.invalidate();if(launcher!=null)launcher.invalidate();}
  else if(stage!=null&&board!=null&&board.remap){board.remap=false;board.invalidate();}
  else if(stage!=null)quit=true;
  else if(launcher!=null&&launcher.page>0){launcher.back();}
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
    board.remap=false;
    if(second==null&&board.getVisibility()!=0)board.setVisibility(0);
    else if(second==null&&board.tab==2){board.tab=0;board.setVisibility(8);}
    else board.tab=(board.tab+1)%3;
   }
   if(action==6){board.remap=false;board.tab=0;board.setVisibility(0);board.tracking(!board.follow);}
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
  int tab,select,mode;boolean remap;
  float zoom=autoFollow?2.5f:1,xoff,yoff,tx,ty,fx,fy;
  boolean drag,follow=autoFollow;
  long confirm;
  float ax,ay,ox,oy;
  final String[] tabs={"MAP","SAMUS","SYSTEM"};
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
  final Rect source=new Rect();
  final RectF target=new RectF();
  // The pack atlas starts with 0-9 and A-Z in 16-pixel cells.
  boolean lettering(Canvas c,String value,float cx,float cy,float size,float width){
   if(graphics.letters==null||value.isEmpty())return false;
   String alphabet="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
   String upper=value.toUpperCase(Locale.ROOT);
   for(int i=0;i<upper.length();i++)if(upper.charAt(i)!=' '&&alphabet.indexOf(upper.charAt(i))<0)return false;
   float step=Math.min(size,width/upper.length()),x=cx-step*upper.length()/2f;
   p.setColor(WHITE);p.setFilterBitmap(false);
   for(int i=0;i<upper.length();i++,x+=step){
    int k=alphabet.indexOf(upper.charAt(i));if(k<0)continue;
    int u=k%16*16,v=k/16*16;source.set(u,v,u+16,v+16);
    target.set(x,cy-step/2,x+step,cy+step/2);
    c.drawBitmap(graphics.letters,source,target,p);
   }
   p.setFilterBitmap(true);return true;
  }
  final int violet=0xff8742d8,magenta=0xffff66c4,navy=0xff101439;
  void facet(Canvas c,int x,int y,int w,int h,int d,int col,int rim){
   Path q=new Path();q.moveTo(x+d,y);q.lineTo(x+w-d,y);q.lineTo(x+w,y+d);q.lineTo(x+w,y+h-d);
   q.lineTo(x+w-d,y+h);q.lineTo(x+d,y+h);q.lineTo(x,y+h-d);q.lineTo(x,y+d);q.close();
   p.setColor(col);c.drawPath(q,p);p.setColor(rim);p.setStrokeWidth(2);p.setStyle(Paint.Style.STROKE);
   c.drawPath(q,p);p.setStyle(Paint.Style.FILL);p.setStrokeWidth(1);
  }
  void caption(Canvas c,String name,float x,float y,int size,int width){
   if(!lettering(c,name,x,y,size,width))text(c,name,x,y+size*.34f,size+2,WHITE);
  }
  void key(Canvas c,String title,int x,int y,int w,int h,boolean on){
   facet(c,x,y,w,h,9,on?0xff532281:navy,on?magenta:line);
   box(c,x+10,y+2,w-20,3,on?GOLD:0xff29649a);
   box(c,x+14,y+h-4,w-28,2,on?magenta:line);
   if(on)for(int j=0;j<3;j++)stroke(c,x+7+j*5,y+h-12,x+12+j*5,y+h-5,2,GOLD);
   if(y==541||w==192)caption(c,title,x+w/2f,y+h/2f+1,y==541?20:15,w-35);
   else text(c,title,x+w/2f,y+h*.5f+7,h>47?21:18,on?WHITE:ice);
  }
  void header(Canvas c,int s){
   int en=(data[5]>>4)*100+(data[5]&15)*10+(data[4]>>4);
   int region=px<0?0:Nav.area(px,py);
   box(c,0,0,800,62,0xff080f28);
   for(int i=0;i<800;i+=14)stroke(c,i,0,i-22,58,2,0xff142648);
   facet(c,244,3,312,51,15,0xff431c6a,magenta);
   box(c,267,5,266,3,GOLD);box(c,267,50,266,2,violet);
   caption(c,paused?"PAUSED":probe?"DIAGNOSTIC":px<0?"STANDBY":nav.region(region),400,30,21,260);
   facet(c,6,6,233,48,9,navy,line);
   caption(c,"ENERGY",69,20,13,95);
   if(px>=0)for(int i=0;i<Math.min(s&255,6);i++){
    box(c,22+17*i,32,13,12,i<en/100?magenta:0xff302250);edge(c,22+17*i,32,13,12,ice);
   }
   text(c,px<0?"—":String.valueOf(en),180,43,34,WHITE);
   if(px>=0&&(s>>>24)>0){
    facet(c,561,6,233,48,9,navy,line);caption(c,"MISSILES",631,30,13,113);
    text(c,((s>>>16)&255)+"/"+(s>>>24),737,39,22,GOLD);
   }else if(px>=0)caption(c,"ROOMS",630,30,14,100);
   if(px>=0&&(s>>>24)==0)text(c,String.valueOf(seen.cardinality()),733,40,26,ice);
   box(c,0,59,800,2,line);box(c,288,59,224,2,Nav.colors[region]);
  }
  void meter(Canvas c,int x,int y,int w){
   facet(c,x,y,w,82,11,navy,0xff4267a9);
   caption(c,"ITEMS",x+51,y+28,14,78);
   text(c,nav.percent()+"%",x+w-51,y+39,30,GOLD);
   int fill=nav.percent();float cell=(w-28)/20f;
   for(int i=0;i<20;i++){
    box(c,x+14+i*cell,y+54,cell-2,13,0xff283259);
    float amount=Math.max(0,Math.min(1,(fill-5*i)/5f));
    if(amount>0)box(c,x+14+i*cell,y+54,(cell-2)*amount,13,i<15?TEAL:magenta);
   }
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
  boolean room(int x,int y){return x>=0&&x<32&&y>=0&&y<32&&seen.get(y*32+x);}
  boolean link(int x,int y,int dx,int dy){
   if(!room(x+dx,y+dy)||Nav.area(x,y)!=Nav.area(x+dx,y+dy))return false;
   if(dy==0)return true;
   return !(room(x-1,y)&&room(x-1,y+dy)||room(x+1,y)&&room(x+1,y+dy));
  }
  void tile(Canvas c,int i){
   int x=i%32,y=i/32;float l=ox+(x-.5f)*ax,t=oy+(y-.5f)*ay;
   if(l>581||t>530||l+ax<12||t+ay<74)return;
   int col=Nav.colors[Nav.area(x,y)],rgb=col&0xffffff;

   boolean left=link(x,y,-1,0),right=link(x,y,1,0),up=link(x,y,0,-1),down=link(x,y,0,1);
   float d=1.4f*zoom,w=ax-(left?0:d)-(right?0:d),h=ay-(up?0:d)-(down?0:d);
   if(!left)l+=d;if(!up)t+=d;
   box(c,l,t,w+.25f,h+.25f,0xb9000000|rgb);
   int border=0xff000000|rgb;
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
  boolean marker(int i){return mode==0&&nav.visible(i,seen);}
  float pinX(int i){return ox+Nav.x[i]*ax+(i==34&&marker(35)?-.28f*ax:i==35&&marker(34)?.28f*ax:0);}
  void pin(Canvas c,int i){
   float x=pinX(i),y=oy+Nav.y[i]*ay,r=Math.min(11,4.7f*zoom);
   boolean boss=Nav.boss(i);
   dot(c,x,y,r+1,ink);dot(c,x,y,r,boss?magenta:GOLD);dot(c,x,y,r*.64f,ink);
   stroke(c,x-r*.42f,y,x-r*.1f,y+r*.33f,r*.23f,WHITE);
   stroke(c,x-r*.1f,y+r*.33f,x+r*.48f,y-r*.35f,r*.23f,WHITE);
  }
  void chart(Canvas c){
   if(!marker(select))select=0;
   project();c.save();c.clipRect(12,74,580,530);box(c,12,74,568,456,0xff03091d);
   for(float x=ox-ax/2-ax*(float)Math.ceil((ox-ax/2-12)/ax);x<581;x+=ax)box(c,x,74,1,456,0xff103156);
   for(float y=oy-ay/2-ay*(float)Math.ceil((oy-ay/2-74)/ay);y<531;y+=ay)box(c,12,y,568,1,0xff103156);
   for(int i=seen.nextSetBit(0);i>=0;i=seen.nextSetBit(i+1))tile(c,i);
   for(int i=1;i<48;i++)if(marker(i))pin(c,i);
   if(px>=0){
    float x=ox+px*ax,y=oy+py*ay,r=Math.min(14,7*zoom);
    float ring=r+3+3*(float)Math.sin(SystemClock.uptimeMillis()*.008);
    p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2);dot(c,x,y,ring,WHITE);p.setStyle(Paint.Style.FILL);p.setStrokeWidth(1);
    dot(c,x,y,r,ink);dot(c,x,y,r*.82f,GOLD);dot(c,x,y,r*.45f,WHITE);
   }else text(c,"Waiting for gameplay",296,305,22,MUTED);
   if(select>0){
    float x=pinX(select),y=oy+Nav.y[select]*ay;
    edge(c,x-ax*.55f,y-ay*.56f,ax*1.1f,ay*1.12f,GOLD);
   }
   c.restore();edge(c,12,74,568,456,line);
   for(int side:new int[]{-1,1})for(int top:new int[]{-1,1}){
    int x=296+284*side,y=302+228*top;
    stroke(c,x-side*44,y,x-side*15,y,4,ice);
    stroke(c,x-side*15,y,x,y-top*15,4,ice);
    stroke(c,x,y-top*15,x,y-top*41,4,ice);
   }
   meter(c,596,74,192);
   caption(c,follow?"FOLLOWING":"FREE MAP",692,184,13,170);
   text(c,px<0?"—":String.format(Locale.ROOT,"%02d   •   %02d",px,py),692,215,20,ice);
   int row=0;
   for(int id:new int[]{35,41,46})if(nav.got.get(id)){
    if(row==0)caption(c,"DEFEATED",692,244,13,168);
    int y=272+row++*26;
    dot(c,610,y-6,5,magenta);tag(c,Nav.label[id],625,y,18,WHITE);
   }
   key(c,mode==0?"HIDE PINS":"SHOW PINS",596,348,192,48,false);
   key(c,"−",596,409,90,51,false);key(c,"+",698,409,90,51,false);
   key(c,follow?"WORLD MAP":"FOLLOW ME",596,473,192,54,follow);
   if(select>0){
    facet(c,25,475,542,42,9,navy,GOLD);
    text(c,Nav.label[select]+(Nav.boss(select)?"   /   Defeated":"   /   Collected"),296,503,20,WHITE);
   }
  }
  protected void onDraw(Canvas c){
   c.scale(getWidth()/800f,getHeight()/600f);int s=data[6];header(c,s);
   if(starting){text(c,hasPack?"Preparing HD graphics…":"Loading cartridge…",400,300,23,ice);postInvalidateDelayed(200);return;}
   if(tab==0)chart(c);
   else if(tab==1)suit(c,px<0?0:s);
   else if(remap)controls(c,-1);
   else{
    String status=probe?"DIAGNOSTIC":!hasPack?"STANDARD NES":data[134]!=0?"HD GRAPHICS ACTIVE":"HD LOADED • WAITING FOR ART";
    text(c,status+"     /     "+data[7]+" × "+data[8],400,98,21,ice);
    text(c,hasPack?hdSummary:"Metroid HDS 0.11",400,130,17,WHITE);
    key(c,paused?"Resume":"Pause",24,153,752,56,false);
    key(c,"Quick save",24,235,370,56,false);key(c,"Quick load",406,235,370,56,false);
    key(c,"Controls",24,318,370,56,true);key(c,"Return to title",406,318,370,56,false);
    String wideLabel=!wideMode?"4:3   /   Original":probe||!hasPack?"16:9   /   HD required":
      data[135]==6?"16:9   /   Door scroll":data[135]==4?"16:9   /   Wide active":data[135]==5?"16:9   /   Side walls":data[135]==3?"16:9   /   Aligning":
      data[135]==1?"16:9   /   Pack unsupported":"16:9   /   Centre only";
    key(c,wideLabel,24,392,752,56,wideMode);
    text(c,"Edge sprite frames   "+data[136]+"   •   Audio underruns   "+underruns,400,479,18,ice);
    text(c,"One manual slot • Save before leaving",400,511,18,MUTED);
   }
   for(int i=0;i<3;i++)key(c,i==2&&remap?"‹  SYSTEM":tabs[i],12+260*i,541,254,50,tab==i);
   if(!remap&&SystemClock.uptimeMillis()<until){box(c,16,76,559,46,0xf0143153);text(c,message,296,106,20,GOLD);}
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
   text(c,"HDS",200,243,23,ice);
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
  // Angular selection indicator.
  void plate(Canvas c,int col,float... pts){
   Path path=new Path();path.moveTo(pts[0],pts[1]);
   for(int i=2;i<pts.length;i+=2)path.lineTo(pts[i],pts[i+1]);
   path.close();p.setColor(col);c.drawPath(path,p);p.setStyle(Paint.Style.STROKE);
   p.setColor(ice);p.setStrokeWidth(1.3f);c.drawPath(path,p);p.setStyle(Paint.Style.FILL);p.setStrokeWidth(1);
  }
  void image(Canvas c,Bitmap bitmap,float x,float y,float w,float h){
   float k=Math.min(w/bitmap.getWidth(),h/bitmap.getHeight());
   float dx=bitmap.getWidth()*k/2,dy=bitmap.getHeight()*k/2;
   p.setColor(WHITE);p.setFilterBitmap(k<1);c.drawBitmap(bitmap,null,new RectF(x-dx,y-dy,x+dx,y+dy),p);p.setFilterBitmap(true);
  }
  void suit(Canvas c,int s){
   if(graphics.panel!=null)image(c,graphics.panel,400,272,240,404);
   else text(c,"S A M U S",400,103,19,ice);
   boolean upgraded=(s&0x2000)!=0;
   Bitmap portrait=upgraded&&picture(2)!=null?picture(2):picture(1);
   if(portrait!=null){
    boolean fromPack=portrait==graphics.power||portrait==graphics.varia;
    if(fromPack&&graphics.glow!=null)image(c,graphics.glow,400,283,222,365);
    image(c,portrait,400,283,222,fromPack?365:342);
   }
   else{
    text(c,"Portrait unavailable",400,264,19,WHITE);
    text(c,"Import HD ZIP",400,298,18,TEAL);
   }
   text(c,px<0?"STANDBY":upgraded?"VARIA SUIT":"POWER SUIT",400,495,17,px<0?MUTED:upgraded?GOLD:TEAL);
   int gear=nav.abilities<<8;
   int left=group(c,"WEAPONS",20,110,gear,new int[]{2,6,7,0});
   int right=group(c,"SUIT",548,110,gear,new int[]{5});
   group(c,"MOVEMENT",548,right,gear,new int[]{4,1,3});
   if((s>>>24)>0){chip(c,20,left,"Missiles",s>>>24);left+=51;}
   if((s&255)>0)chip(c,20,left,"Energy tanks",s&255);
   meter(c,548,428,232);
  }
  void chip(Canvas c,int x,int y,String name,int count){
   int id=name.equals("Missiles")?8:name.equals("Energy tanks")?9:Arrays.asList(gears).indexOf(name);
   Bitmap badge=id>=0?graphics.badges[id]:null;
   facet(c,x,y,232,43,7,navy,line);box(c,x+7,y,28,2,GOLD);
   if(badge!=null){
    int span=id==8?101:id==9?78:80;
    float scale=id==8?1.73f:id==9?2.12f:2.5f;
    source.set(0,0,span,6);target.set(x+9,y+22-3*scale,x+9+span*scale,y+22+3*scale);
    p.setFilterBitmap(true);p.setColor(WHITE);c.drawBitmap(badge,source,target,p);
   }else tag(c,name,x+15,y+28,20,WHITE);
   if(count>0)text(c,""+count,x+207,y+28,18,GOLD);
  }
  int group(Canvas c,String title,int x,int y,int s,int[] items){
   int mask=0;for(int id:items)mask|=256<<id;
   if((s&mask)==0)return y;
   if(!lettering(c,title,x+title.length()*8,y-6,16,225))tag(c,title,x,y,19,ice);box(c,x,y+10,232,1,line);box(c,x,y+9,32,3,GOLD);
   for(int id:items)if((s&(256<<id))!=0){chip(c,x,y+21,gears[id],0);y+=51;}
   return y+48;
  }
  void pickPin(float x,float y){
   float best=24*24;int found=0;
   for(int i=1;i<48;i++){
    if(!marker(i))continue;
    float dx=pinX(i)-x,dy=oy+Nav.y[i]*ay-y;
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
     if(y>=541&&x>=12&&x<788){remap=false;tab=(int)(x-12)/260;capture=-1;confirm=0;}
     else if(tab==0&&x>=596){
      if(y>=348&&y<=396){mode=1-mode;select=0;}
      if(y>=409&&y<=460){float old=zoom;zoom=Math.min(5,Math.max(1,zoom+(x<692?-1:1)));xoff*=zoom/old;yoff*=zoom/old;}
      if(y>=473&&y<=527)tracking(!follow);
     }else if(tab==0&&x<580&&y>=74&&y<530)pickPin(x,y);
     else if(tab==2&&remap)controlTouch(x,y);
     else if(tab==2){
      if(y>=153&&y<=209)paused=!paused;
      if(y>=235&&y<=291){
       if(x<400)command=1;
       else if(SystemClock.uptimeMillis()<confirm){command=2;confirm=0;}else{flash("Tap Quick load again to restore");confirm=until;}
      }
      if(x>=24&&x<=776&&y>=392&&y<=448){
       wideMode=!wideMode;getSharedPreferences("controller",0).edit().putBoolean("wide9",wideMode).apply();
       if(paused)flash("Resume to change display");
      }
      if(y>=318&&y<=374){if(x<400){remap=true;confirm=0;}else{introduced=false;quit=true;}}
     }break;
   }
   invalidate();return true;
  }
 }
 class Launcher extends Board {
  final boolean rom=new File(home,"Game.nes").isFile(),pack=new File(home,"HdPacks/Game/hires.txt").isFile();
  int page=introduced?1:0,index,row;String note="";
  float scale,left,top;
  final String[] options={rom?(pack?"Start HD":"Start NES"):"Select cartridge","Import NES","Import HD ZIP","System",pack&&rom?"Play without HD":"Setup guide","Title screen"};
  final String[] system={"Controls","Artwork","Test displays","Back"};
  final String[] images={"Title background","Standard portrait","Varia portrait","Restore defaults","Back"};
  final String[] hints={"Choose a title image. A landscape crop works best.","Use one standing pose with a transparent background.","Shown when the Varia suit is active.","Remove custom pictures and use available HD pack artwork.","Return to System"};
  Launcher(){super(Main.this);setFocusable(true);setFocusableInTouchMode(true);}
  String[] list(){return page==1?options:page==2?system:images;}
  void change(int next){
   introduced=next!=0;page=next;index=row=0;capture=-1;note="";confirm=0;invalidate();
  }
  void back(){if(page==1)change(0);else if(page==2)change(1);else change(2);}
  void choose(int i){
   if(busy)return;
   if(page==0){change(1);return;}
   if(page==4){controlAction(i);return;}
   index=i;
   if(page==3){
    if(i<3)pick(i+3);
    else if(i==3){
     if(SystemClock.uptimeMillis()<confirm)clearImages();
     else{note="Select again to remove your custom pictures.";confirm=SystemClock.uptimeMillis()+4000;}
    }else back();
   }else if(page==2){
    if(i==0)change(4);else if(i==1)change(3);else if(i==2)launch(true);else back();
   }else switch(i){
    case 0:if(rom){plain=false;launch(false);}else pick(1);break;
    case 1:pick(1);break;
    case 2:pick(2);break;
    case 3:change(2);break;
    case 4:if(pack&&rom){plain=true;launch(false);}else note="Select your US .nes file, then the HD ZIP containing hires.txt.";break;
    case 5:change(0);break;
   }
   invalidate();
  }
  boolean keyPress(int code,boolean first){
   if(code!=96&&code!=97&&code!=66&&code!=23&&code!=108&&(code<19||code>22))return false;
   if(!first||busy)return true;
   if(code==97){if(page>0)back();}
   else if(code>=19&&code<=22){
    int d=code==19||code==21?-1:1;
    if(page==4)row=(row+d+8)%8;
    else if(page>0){int n=list().length;index=(index+d+n)%n;note="";confirm=0;}
   }else choose(page==4?row:index);
   invalidate();return true;
  }
  // Original angular lettering on a 100 by 100 grid.
  final String letters="METROIDHS";
  final String[] contours={
   "0,100 0,0 25,0 50,43 75,0 100,0 100,100 75,100 75,42 50,81 25,42 25,100",
   "0,0 100,0 90,21 25,21 25,39 83,39 73,59 25,59 25,79 100,79 90,100 0,100",
   "0,0 100,0 92,23 63,23 63,100 37,100 37,23 8,23",
   "0,100 0,0 82,0 100,18 100,48 80,63 100,100 71,100 52,66 25,66 25,100|25,21 25,45 68,45 75,38 75,28 68,21",
   "0,21 21,0 79,0 100,21 100,79 79,100 21,100 0,79|26,29 26,71 34,79 66,79 74,71 74,29 66,21 34,21",
   "0,0 100,0 100,100 0,100",
   "0,0 73,0 100,25 100,75 73,100 0,100|26,21 26,79 61,79 74,66 74,34 61,21",
   "0,0 26,0 26,38 74,38 74,0 100,0 100,100 74,100 74,60 26,60 26,100 0,100",
   "19,0 100,0 89,21 31,21 25,27 25,34 31,40 81,40 100,58 100,81 81,100 0,100 11,79 68,79 75,72 75,66 69,60 19,60 0,42 0,18"
  };
  Path word(String value){
   Path path=new Path();path.setFillType(Path.FillType.EVEN_ODD);float cursor=0;
   for(char letter:value.toCharArray()){
    float w=letter=='I'?.32f:1;
    for(String poly:contours[letters.indexOf(letter)].split("[|]")){
     boolean first=true;
     for(String point:poly.split(" ")){
      String[] pair=point.split(",");float y=Integer.parseInt(pair[1]),x=cursor+w*Integer.parseInt(pair[0])+(100-y)*.14f;
      if(first)path.moveTo(x,y);else path.lineTo(x,y);first=false;
     }
     path.close();
    }
    cursor+=100*w+8;
   }
   return path;
  }
  final Path title=word("METROID"),suffix=word("HDS");
  void logo(Canvas c,Path path,float x,float y,float k,boolean fire){
   c.save();c.translate(x,y);c.scale(k,k);p.setStyle(Paint.Style.STROKE);p.setStrokeJoin(Paint.Join.ROUND);
   p.setStrokeWidth(12);p.setColor(0xff050313);c.drawPath(path,p);
   p.setStrokeWidth(3);p.setColor(fire?0xffffcb56:0xff9fffff);c.drawPath(path,p);
   p.setStyle(Paint.Style.FILL);p.setStrokeWidth(1);p.setColor(WHITE);
   int[] colors=fire?new int[]{0xfffff5be,0xffffaf20,0xffff5417,0xffae062d,0xffff5923}:new int[]{WHITE,0xff8cffff,0xff29caff,0xff164eb5,TEAL};
   p.setShader(new LinearGradient(0,0,0,100,colors,new float[]{0,.32f,.51f,.78f,1},Shader.TileMode.CLAMP));
   c.drawPath(path,p);p.setShader(null);c.restore();
  }
  void sky(Canvas c){
   box(c,0,0,1280,720,0xff02030d);
   if(picture(0)!=null){image(c,picture(0),640,360,1280,720);return;}
   Random r=new Random(107);
   for(int i=0;i<590;i++){
    int x=r.nextInt(1280),y=r.nextInt(710);
    dot(c,x,y,i%23==0?1.7f:.9f,i%3==0?WHITE:0xff577caf);
    if(i%73==0){box(c,x-5,y,11,1,ice);box(c,x,y-5,1,11,ice);}
   }
   p.setShader(new RadialGradient(570,1310,994,new int[]{0xff03031a,0xff13114a,0xff35468e,0xff47beed,0xffc1faff,0x672861dd,0x002c55ff},new float[]{0,.77f,.85f,.877f,.88f,.891f,1},Shader.TileMode.CLAMP));
   box(c,0,305,1280,415,WHITE);p.setShader(null);
   for(int i=0;i<96;i++){
    int x=r.nextInt(1280),y=445+r.nextInt(283);
    if(Math.hypot(x-570,y-1310)<853)box(c,x,y,2+r.nextInt(6),2,0x8effae53);
   }
   p.setShader(new LinearGradient(0,500,0,720,0x00000000,0xff02030d,Shader.TileMode.CLAMP));
   box(c,0,500,1280,220,WHITE);p.setShader(null);
  }
  protected void onDraw(Canvas c){
   scale=Math.min(getWidth()/1280f,getHeight()/720f);left=(getWidth()-1280*scale)/2;top=(getHeight()-720*scale)/2;
   c.translate(left,top);c.scale(scale,scale);sky(c);
   if(page==0){
    boolean hd=art[0]==null&&graphics.planet!=null&&graphics.logo!=null;
    if(hd){
     image(c,graphics.logo,640,180,934,245);
     logo(c,suffix,536,313,.64f,false);
    }else if(art[0]==null){
     logo(c,title,127,122,1.5f,true);logo(c,suffix,513,311,.78f,false);
     for(int i=0;i<3;i++){box(c,281+i*35,337+i*9,201-i*35,3,TEAL);box(c,799,337+i*9,201-i*35,3,TEAL);}
    }
    int py=hd?446:583;
    box(c,426,py-31,428,62,0xd204091c);edge(c,426,py-31,428,62,ice);
    if(!lettering(c,"PRESS START",640,py,26,380))text(c,"P R E S S    S T A R T",640,py+11,30,WHITE);
    box(c,0,660,1280,60,hd?0x65020310:0xe5020310);
    text(c,note.isEmpty()?"M E T R O I D   H D S       /       0.11       •       A Y N   T H O R":note,640,698,18,ice);
    return;
   }
   box(c,0,0,1280,720,0xc1030314);
   if(page==4){
    c.translate(160,0);c.scale(1.2f,1.2f);controls(c,row);key(c,"‹   BACK TO SYSTEM",26,532,750,52,false);return;
   }
   if(graphics.logo!=null)image(c,graphics.logo,330,140,536,142);
   else logo(c,title,61,100,.78f,true);
   logo(c,suffix,231,215,.61f,false);
   if(!lettering(c,page==1?"MISSION SELECT":page==2?"SYSTEM":"ARTWORK",330,333,23,480))text(c,page==1?"M I S S I O N   S E L E C T":page==2?"S Y S T E M":"A R T W O R K",330,341,27,WHITE);
   box(c,113,371,434,2,line);
   if(page==3&&index<3&&picture(index)!=null)image(c,picture(index),330,487,414,186);
   else{
    text(c,rom?"CARTRIDGE   /   READY":"CARTRIDGE   /   EMPTY",330,431,21,rom?ice:MUTED);
    text(c,pack?"HD PACK   /   INSTALLED":"HD PACK   /   EMPTY",330,479,21,pack?ice:MUTED);
   }
   String[] items=list();
   for(int i=0;i<items.length;i++){
    int y=80+i*85;boolean hit=i==index;
    box(c,662,y,540,70,hit?0xf3113974:0xea060f28);edge(c,662,y,540,70,hit?ice:line);
    box(c,662,y,6,70,hit?GOLD:line);box(c,1170,y+67,32,3,hit?WHITE:blue);
    if(hit)plate(c,GOLD,688,y+24,705,y+35,688,y+46);
    float size=Math.min(22,375f/items[i].length());
    if(!lettering(c,items[i],730+size*items[i].length()/2,y+35,size,375))tag(c,items[i],730,y+46,29,hit?WHITE:MUTED);
    if(page==3&&i<3&&picture(i)!=null)tag(c,art[i]!=null?"SET":"HD",1124,y+42,17,ice);
   }
   box(c,48,610,1184,1,line);
   String msg=note.isEmpty()?page==3?hints[index]:"D-pad   Navigate           A   Select           B   Back":note;
   p.setTextSize(20);int n=p.breakText(msg,true,1160,null);
   tag(c,msg.substring(0,n),60,650,20,note.isEmpty()?ice:GOLD);
   if(n<msg.length())tag(c,msg.substring(n,Math.min(msg.length(),n+p.breakText(msg.substring(n),true,1160,null))),60,680,20,GOLD);
  }
  public boolean onTouchEvent(MotionEvent e){
   if(busy||scale<=0||e.getActionMasked()!=MotionEvent.ACTION_UP)return true;
   float x=(e.getX()-left)/scale,y=(e.getY()-top)/scale;
   if(page==0)change(1);
   else if(page==4){
    if(y>=638)back();else controlTouch((x-160)/1.2f,y/1.2f);
   }else if(x>=662&&x<=1202&&y>=80&&(y-80)%85<=70){
    int i=(int)((y-80)/85);if(i<list().length)choose(i);
   }
   return true;
  }
 }
}
