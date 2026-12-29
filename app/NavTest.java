package uk.thor.atlas;
class NavTest {
 public static void main(String[] args){
  Nav n=new Nav(); int[] v=new int[134];
  assert Nav.x.length==48&&Nav.y.length==48;
  v[9]=1;v[10]=2;v[11]=6;
  v[12]=0x4e;v[13]=0x10;v[14]=0x4b;v[15]=0x26;v[16]=0xe5;v[17]=0x28;
  n.read(v);assert n.got.get(2)&&n.got.get(3)&&n.got.get(35)&&n.got.get(41)&&n.got.cardinality()==4;
  v[9]=128;v[10]=128;v[11]=0;n.read(v);assert n.got.cardinality()==2;
  v[9]=v[10]=0;n.read(v);assert n.got.isEmpty();
  v[2]=2;v[3]=11;v[131]=32;n.read(v);assert !n.got.get(46);v[132]=9;n.read(v);assert n.got.get(46);v[132]=0;
  v[131]=0;v[2]=19;v[3]=9;v[6]=128<<8;n.read(v);assert n.got.get(43)&&!n.got.get(16);
  n.clear();n.read(v);assert n.got.isEmpty();
  v[6]=0;
  for(int i=1;i<48;i++){
   if(Nav.type[i]>=10)continue;
   n.clear();v[11]=2;v[12]=((Nav.x[i]&7)<<5)|Nav.y[i];v[13]=(Nav.type[i]<<2)|(Nav.x[i]>>3);
   n.read(v);assert n.got.get(i)&&n.got.cardinality()==1;
  }
  n.clear();v=new int[135];java.util.BitSet seen=new java.util.BitSet();
  assert n.percent()==0&&!n.region(2).equals("KRAID")&&!n.region(3).equals("RIDLEY");
  for(int id=1;id<48;id++){
   assert !n.visible(id,seen);seen.set(32*Nav.y[id]+Nav.x[id]);assert !n.visible(id,seen);
  }
  v[9]=1;n.read(v);assert n.percent()==0&&n.visible(35,seen)&&!n.visible(41,seen);
  assert !n.visible(35,new java.util.BitSet())&&n.region(2).equals("KRAID");
  v[6]=128<<8;n.read(v);assert n.percent()==2;
  v[6]=64<<8;n.read(v);assert n.percent()==5;
  v[6]=128<<8;n.read(v);assert n.percent()==5;
  n.clear();v=new int[135];int entries=0;
  for(int id=1;id<48;id++)if(Nav.type[id]<10){
   v[12+entries++]=((Nav.x[id]&7)<<5)|Nav.y[id];
   v[12+entries++]=(Nav.type[id]<<2)|(Nav.x[id]>>3);
  }
  v[11]=entries;n.read(v);assert n.percent()==100;
  n.read(v);assert n.percent()==100;n.clear();assert n.percent()==0;
  System.out.println("Passed fog, marker, alias, percentage, duplicate and reset tests");
  System.out.println("Passed pickup coordinates, doors, statue flags, Mother Brain, repeatable beam and rollback checks");
 }
}
