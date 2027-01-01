// All inputs are sampled on the simulation thread. Leave legacy pads untouched.
int hds_easy,hds_modern,hds_weather,hds_keys,hds_crouch,hds_aim;
static int lowered,launching,morph;
static int fresh,previous,buffered;
static void clear_motion(int start){
 launching=morph=0;fresh=start;previous=buffered=hds_crouch=hds_aim=0;
}
static int playable(const uint8_t*r){return !r[29]&&r[30]==3&&(r[768]<=5||r[768]==255);}
static uint8_t input_frame(uint8_t key){
 uint8_t*r=(void*)cyc_cpu_ram();lowered=launching=0;
 int raw=key|(hds_keys&3584),edge=raw&~previous;
 previous=raw;hds_aim=0;
 if(!playable(r)){morph=hds_crouch=buffered=0;return key;}
 int ground=r[768]==0||r[768]==255,ball=r[769]<=8;
 int running=r[768]==1&&!r[776]&&!r[788];
 if((edge&512)&&ball)return (key&~15)|8;
 if((edge&512)&&(ground||running))morph=7;
 if(morph){
  if(ball||(!ground&&!running))morph=0;
  else{
   --morph;hds_crouch=buffered=0;
   return (key&~15)|((ground&&(morph&1))?4:0);
  }
 }
 if(!hds_modern)return key;
 if(edge&128)buffered=6;
 launching=(ground||running)&&((edge&128)||buffered);
 if((ground||running)&&buffered){key|=128;buffered=0;}
 if(buffered){buffered--;if(r[776]<128)key&=~128;}
 if(!ground||(key&139)||(edge&512))hds_crouch=0;
 if(ground&&!(edge&512)&&(raw&4)){
  key&=~4;
  if(edge&4){
   if(hds_crouch){hds_crouch=0;key|=4;}
   else if(!(key&131))hds_crouch=1;
  }
 }
 if(!ball){
  int triggers=(raw>>10)&3;
  if(triggers==3){key=(key&~4)|8;hds_crouch=0;}
  else if(triggers){hds_aim=triggers==1?1:-1;key&=~12;}
  else if(!ground&&!running&&(raw&4)){hds_aim=2;key&=~12;}
 }
 // Keep the bottom collision edge in place. Restore the standing
 // coordinate before persistence, camera tracking and the next input.
 if(hds_crouch&&r[769]==15&&r[781]<235){
  r[769]=11;r[781]+=4;lowered=1;
 }
 return key;
}
static void after_frame(void){
 uint8_t*r=(void*)cyc_cpu_ram();
 if(lowered){
  if(r[769]==11)r[769]=15;
  if(r[781]>=4)r[781]-=4;
 }
 if(fresh&&!r[29]&&r[30]==3){
  if(hds_easy&&r[262]==0&&r[263]==3){r[262]=0x90;r[263]=9;}
  fresh=0;
 }
 if(!hds_modern||!playable(r))return;
 // Give a successful takeoff a small 8.8 velocity adjustment once.
 if(launching&&(r[768]==1||r[768]==2)&&r[776]>=0xf8&&r[776]<0xff){
  unsigned vy=(r[776]<<8)+r[0x312]-36;
  r[776]=vy>>8;r[0x312]=vy;
 }
}
// Apply to the actual slot after velocity initialisation, even if it
// was still occupied at the beginning of this simulation tick.
static signed char wave_dir[3];
void hds_fire(unsigned index){
  if(index>=208&&index<=240&&!(index&15))wave_dir[(index-208)/16]=0;
  if(!hds_modern||(!hds_aim&&!hds_crouch)||index<0xd0||index>0xf0||(index&15))return;
  uint8_t*r=(void*)cyc_cpu_ram(),*p=r+768+index;
  int dx=(int8_t)p[9],speed=abs(dx);
  if(!speed)return;
  int dy=hds_crouch?(lowered?4:8):0;
  if(hds_aim){
   int diag=(speed*181+128)/256;
   if(p[0]==2)wave_dir[(index-208)/16]=hds_aim;
   p[9]=hds_aim==2?0:dx<0?-diag:diag;
   p[8]=hds_aim==2?speed:diag*hds_aim;
   dy+=hds_aim==2?18:8*hds_aim;
   if(hds_aim==2){p[14]=r[782];p[12]=r[780];}
  }
  if(p[13]+dy>=0&&p[13]+dy<240)p[13]+=dy;
}
// Sample the hole before the cartridge allocates an enemy. Existing
// enemies still update and draw normally outside the native viewport.
unsigned char hds_read(unsigned addr,unsigned char value){
 const uint8_t *r=cyc_cpu_ram();
 if(addr>=0x728&&addr<0x748){
  if(hds_easy&&(r[0x49]&2)&&((r[addr+4]^r[0xff])&1)!=(r[addr+3]<r[0xfd]))return 255;
  return value;
 }
 if(addr<0x3d8||addr>0x3f9||!hds_modern)return value;
 const uint8_t*p=r+(addr&~15u);
 int aim=wave_dir[(addr-0x3d8)/16];
 if(!aim||*p!=2)return value;
 int dx=(int8_t)p[9],wave=(int8_t)p[8];
 if(aim==2)return (addr&1)?-wave:4;
 int side=(wave*181+(wave<0?-128:128))/256;
 return (addr&1)?dx-(dx<0?-1:1)*aim*side:aim*abs(dx)+side;
}
