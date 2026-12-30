"""Only select the menu and equipment images from the user's local pack."""
import io,zipfile,sys
from pathlib import Path
if len(sys.argv)>1:
 z=zipfile.ZipFile(sys.argv[1])
 if 'OpenMeMetroidHD/MetroidHD.zip' in z.namelist():
  z=zipfile.ZipFile(io.BytesIO(z.read('OpenMeMetroidHD/MetroidHD.zip')))
 target=Path('assets/art')
 target.mkdir(parents=True,exist_ok=True)
 for name in ['mmtitle','mmtitletext5','Letters']+['PauseScreen'+part for part in 'Power Varia SamusGlow5 Menu Bombs HighJump LongBeam ScrewAttack MorphBall VariaSuit WaveBeam IceBeam Missiles EnergyTanks'.split()]:
  n=name+'.png'
  if n in z.namelist() and z.getinfo(n).file_size<=4194304:(target/n).write_bytes(z.read(n))
