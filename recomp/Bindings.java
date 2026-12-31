package uk.thor.atlas;

// Android KeyEvent codes. Fixed directions and Back keep navigation recoverable.
final class Bindings {
 static final String[] actions={"Jump","Fire","Missiles","Start","Pause","Next tab","Previous tab","Morph ball","Aim down","Aim up"};
 static final int[] defaults={96,99,100,108,109,103,102,97,104,105};
 static final int[] codes={96,97,99,100,102,103,104,105,106,107,108,109};
 static final String[] labels={"B","A","Y","X","L1","R1","L2","R2","L3","R3","Start","Select"};
 // Android reports positions in Xbox order. The Thor prints B at the
 // bottom and Y on the left. Keep explicit remaps from the old build.
 static final int[] legacy={97,100,99,108,109,103,102,96,104,105};
 int[] keys=defaults.clone();
 void restore(int[] saved,boolean old){
  if(old&&java.util.Arrays.equals(saved,legacy))return;
  for(int i=0;i<keys.length;i++)bind(i,saved[i]);
 }
 static String name(int code){
  for(int i=0;i<codes.length;i++)if(codes[i]==code)return labels[i];
  return "";
 }
 int find(int code){
  for(int i=0;i<keys.length;i++)if(keys[i]==code)return i;
  return -1;
 }
 boolean bind(int action,int code){
  if(action<0||action>=keys.length||name(code).isEmpty())return false;
  int old=find(code);
  if(old>=0)keys[old]=keys[action];
  keys[action]=code;return true;
 }
 String label(int i){return name(keys[i]);}
 static int bit(int action){
  switch(action){case 0:return 256;case 1:return 1;case 2:return 4;case 3:return 8;case 7:return 512;case 8:return 1024;case 9:return 2048;default:return 0;}
 }
}
