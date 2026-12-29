package uk.thor.atlas;

// Android KeyEvent codes. Fixed directions and Back keep navigation recoverable.
final class Bindings {
 static final String[] actions={"Jump","Fire","Missiles","Start","Pause","Next tab","Follow me"};
 static final int[] defaults={96,97,109,108,102,103,99};
 static final int[] codes={96,97,99,100,102,103,104,105,106,107,108,109};
 static final String[] labels={"A","B","X","Y","L1","R1","L2","R2","L3","R3","Start","Select"};
 int[] keys=defaults.clone();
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
  switch(action){case 0:return 256;case 1:return 1;case 2:return 4;case 3:return 8;default:return 0;}
 }
}
