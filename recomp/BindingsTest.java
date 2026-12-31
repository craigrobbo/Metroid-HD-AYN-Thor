package uk.thor.atlas;
import java.util.Arrays;
class BindingsTest {
 public static void main(String[] args){
  Bindings b=new Bindings();
  assert Arrays.equals(b.keys,new int[]{96,99,100,108,109,103,102,97,104,105});
  assert Bindings.bit(b.find(96))==256 && Bindings.bit(b.find(99))==1;
  assert (Bindings.bit(b.find(104))|Bindings.bit(b.find(105)))==3072;
  b.restore(Bindings.legacy,true);
  assert b.label(0).equals("B")&&b.label(1).equals("Y")&&b.label(2).equals("X")&&b.label(7).equals("A");
  assert !b.bind(0,4)&&!b.bind(2,19);
  for(int i=0;i<b.keys.length;i++)for(int k:Bindings.codes){
   assert b.bind(i,k)&&b.find(k)==i;
   for(int j=0;j<b.keys.length;j++)assert b.find(b.keys[j])==j;
  }
  Bindings restored=new Bindings();
  restored.restore(b.keys,true);
  assert Arrays.equals(restored.keys,b.keys);
  System.out.println("Controller swaps and persistence passed");
 }
}
