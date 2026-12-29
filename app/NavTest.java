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
  v[2]=2;v[3]=11;v[131]=32;n.read(v);assert n.got.get(46);
  v[131]=0;v[2]=19;v[3]=9;v[6]=128<<8;n.read(v);assert n.got.get(43)&&!n.got.get(16);
  n.clear();n.read(v);assert n.got.isEmpty();
  v[6]=0;
  for(int i=1;i<48;i++){
   if(Nav.type[i]>=10)continue;
   v[11]=2;v[12]=((Nav.x[i]&7)<<5)|Nav.y[i];v[13]=(Nav.type[i]<<2)|(Nav.x[i]>>3);
   n.read(v);assert n.got.get(i)&&n.got.cardinality()==1;
  }
  System.out.println("Passed pickup coordinates, doors, statue flags, Mother Brain, repeatable beam and rollback checks");
 }
}
