import zipfile,io,tempfile,subprocess
from pathlib import Path
s=Path('app/Main.java').read_text()
with tempfile.TemporaryDirectory() as d:
 d=Path(d)
 inner=io.BytesIO()
 with zipfile.ZipFile(inner,'w') as z:
  z.writestr('hires.txt','<scale>2')
  z.writestr('HudGraphics.png',b'fixture')
 (d/'inner.zip').write_bytes(inner.getvalue())
 with zipfile.ZipFile(d/'outer.zip','w') as z:
  z.writestr('OpenMeMetroidHD/AlternateArtAndMusic/AlternateHDPacks/8BitTroid.zip',b'skip')
  z.writestr('OpenMeMetroidHD/MetroidHD.zip',inner.getvalue())
 with zipfile.ZipFile(d/'bad.zip','w') as z:z.writestr('../stray','invalid')
 (d/'Check.java').write_text('import java.io.*; import java.util.zip.*; class Check {File home=new File("files");'+s[s.index(' static void copy'):s.index(' public void onActivityResult')]+'''
 public static void main(String[] args)throws Exception{
  Check test=new Check();
  for(String filename:new String[]{"inner.zip","outer.zip","bad.zip"}){
   boolean bad=filename.equals("bad.zip");
   try{test.unpack(new FileInputStream(filename));if(bad)throw new Error();}
   catch(IOException e){if(!bad)throw e;}
   if(!new File(test.home,"HdPacks/Game/HudGraphics.png").isFile()||new File(test.home,"stray").exists())throw new Error();
   System.out.println(filename+" passed");
  }
 }
}''')
 subprocess.run(['java','Check.java'],cwd=d,check=True)
