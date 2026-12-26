// Compile with A.1 in isolated input directory. Capture moving pixels before daylight.
#define main original_main
#include "render-engine/scene.cpp"
#undef main
void block(const vector<unsigned char>&);
int main(){
 init();original=load("clean-study-02");repair=load("window-repair");exterior();recover();dynamics();
 vector<u8> still(N*4);
 for(int i=0;i<N;i++){P c=base[i];still[4*i]=toU8(c.b);still[4*i+1]=toU8(c.g);still[4*i+2]=toU8(c.r);}
 fwrite(still.data(),1,still.size(),stdout);
 Img frame;vector<u8> bytes(424*600*4);
 for(int n=0;n<frames;n++){
  fill(opacityField.begin(),opacityField.end(),0);
  compose(frame,tau*n/frames,-1);
  int p=0;
  for(int y=0;y<600;y++)for(int x=0;x<424;x++){
   int i=id(x,y);P c=frame[i];
   bytes[p++]=toU8(c.b);bytes[p++]=toU8(c.g);bytes[p++]=toU8(c.r);bytes[p++]=toU8(255*opacityField[i]);
  }
  fwrite(bytes.data(),1,bytes.size(),stdout);
 }
}
