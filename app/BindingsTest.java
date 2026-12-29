package uk.thor.atlas;
import java.util.Arrays;
class BindingsTest {
 public static void main(String[] args){
  Bindings b=new Bindings();
  assert Bindings.bit(b.find(96))==256 && Bindings.bit(b.find(97))==1;
  assert !b.bind(0,4)&&!b.bind(2,19);
  for(int i=0;i<b.keys.length;i++)for(int k:Bindings.codes){
   assert b.bind(i,k)&&b.find(k)==i;
   for(int j=0;j<b.keys.length;j++)assert b.find(b.keys[j])==j;
  }
  Bindings restored=new Bindings();
  for(int i=0;i<b.keys.length;i++)restored.bind(i,b.keys[i]);
  assert Arrays.equals(restored.keys,b.keys);
  System.out.println("Controller swaps and persistence passed");
 }
}
