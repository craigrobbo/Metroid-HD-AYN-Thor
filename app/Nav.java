package uk.thor.atlas;
import java.util.BitSet;

// Coordinates are used only to label confirmed discoveries.
final class Nav {
 static final int[] colors={0xff28d8fa,0xffff8a39,0xff728fff,0xffff59a7,0xffc5d2e8};
 static final String[] names={"BRINSTAR","NORFAIR","DEPTHS","CAVERNS","TOURIAN"};
 static final int[] x={0,3,2,18,7,25,25,22,18,17,27,28,27,26,28,27,26,20,19,15,26,19,20,18,28,15,24,27,7,9,4,5,10,10,8,8,25,18,17,20,24,17,15,19,9,3,2,1};
 static final int[] y={0,14,14,11,5,7,5,11,14,15,17,11,11,11,10,10,12,15,15,16,19,22,22,21,20,2,3,3,18,21,21,27,22,25,29,29,22,24,25,30,27,29,29,9,14,2,11,3};
 static final String[] label=new String[48];
 static final int[] type=new int[48];
 static {
  for(int i=1;i<48;i++){label[i]="Missile tank";type[i]=9;}
  for(int i:new int[]{5,20,27,32,34,38,42,44}){label[i]="Energy tank";type[i]=8;}
  int[] id={6,10,4,19,2,25,23,16,43};
  String[] item={"Bombs","High jump","Long beam","Screw attack","Morph ball","Varia suit","Wave beam","Ice beam","Ice beam"};
  for(int i=0;i<id.length;i++){label[id[i]]=item[i];type[id[i]]=Math.min(i,7);}
  int[] way={1,7,28,35,36,41,45,46,47};
  String[] what={"Start","Norfair lift","Kraid lift","Kraid","Ridley lift","Ridley","Tourian gate","Mother Brain","Escape"};
  for(int i=0;i<way.length;i++){label[way[i]]=what[i];type[way[i]]=boss(way[i])?11:10;}
 }
 static boolean boss(int i){return i==35||i==41||i==46;}
 static int area(int x,int y){
  if(x<=12){
   if((y>=16&&!(x==6&&y<=17))||y>=18)return 2;
   if((y>=7&&y<=11&&x<=10)||(x<=3&&y<=6))return 4;
   return 0;
  }
  if(y>=24||(y>=22&&x>=24&&x<=25))return 3;
  if(y>=13||(x>=24&&y>=9)||(x==22&&y==12))return 1;
  return 0;
 }
 final BitSet got=new BitSet(48);
 // Count distinct abilities once, including the two interchangeable Ice Beam sources.
 // Each expansion location counts once, even beyond the HUD energy capacity.
 int abilities;
 final BitSet acquired=new BitSet(48);
 int percent(){
  int count=Integer.bitCount(abilities&255),total=8;
  for(int i=1;i<type.length;i++)if(type[i]==8||type[i]==9){
   total++;if(got.get(i))count++;
  }
  return count*100/total;
 }
 boolean visible(int id,BitSet explored){
  return id>0&&id<48&&type[id]!=10&&got.get(id)&&explored.get(y[id]*32+x[id]);
 }
 String region(int area){
  if(area==2&&got.get(35))return "KRAID";
  if(area==3&&got.get(41))return "RIDLEY";
  return names[area];
 }
 int lastGear=-1;
 void clear(){lastGear=-1;ice=0;got.clear();abilities=0;acquired.clear();}
 void read(int[] v){
  int gear=(v[6]>>>8)&255;
  if(v[9]==255||v[10]==255||v[11]>118||(v[11]&1)!=0)return;
  got.clear();
  abilities=(abilities&192)|gear;
  got.set(35,(v[9]&129)!=0);
  got.set(41,(v[10]&130)!=0);
  got.set(46,area(v[2],v[3])==4&&(v[132]+v[133]>0));
  for(int j=12;j<12+v[11];j+=2){
   int a=v[j],b=v[j+1],cx=(a>>>5)|((b&3)<<3),cy=a&31,t=b>>>2;
   if(t>=10)continue; // red doors and other non-item events
   for(int i=1;i<48;i++)if(type[i]==t&&x[i]==cx&&y[i]==cy)got.set(i);
  }
  // Repeatable beams may leave no permanent record. Only mark observed locations.
  for(int i=1;i<48;i++)if(type[i]<7&&(gear&(1<<type[i]))!=0)got.set(i);
  if((gear&128)!=0){
   if(lastGear>=0&&(lastGear&128)==0){
    for(int i:new int[]{16,43})if(Math.abs(x[i]-v[2])+Math.abs(y[i]-v[3])<=1)ice=i;
   }
   if(ice!=0)got.set(ice);
  } else ice=0;
  for(int i=1;i<48;i++)if(type[i]<8&&got.get(i)){
   abilities|=1<<type[i];if(type[i]>=6)acquired.set(i);
  }
  got.or(acquired);
  lastGear=gear;
 }
 int ice;
}
