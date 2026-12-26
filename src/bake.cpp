#include <zstd.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <vector>
#include <fstream>
using namespace std;
using Bytes=vector<unsigned char>;
void block(Bytes const& data){
 static auto ctx=ZSTD_createCCtx();
 static Bytes out;
 out.resize(ZSTD_compressBound(data.size()));
 ZSTD_CCtx_setParameter(ctx,ZSTD_c_compressionLevel,5);
 ZSTD_CCtx_setParameter(ctx,ZSTD_c_checksumFlag,1);
 size_t n=ZSTD_compress2(ctx,out.data(),out.size(),data.data(),data.size());
 assert(!ZSTD_isError(n)&&n<UINT32_MAX);
 uint32_t size=n;fwrite(&size,4,1,stdout);fwrite(out.data(),1,n,stdout);
}
int main(){
 constexpr int W=424,H=600,P=W*H;
 uint32_t header[]={0x32504a, W,H,450,30,30,1536};
 fwrite(header,4,7,stdout);
 Bytes atlas(1536*1536*4);
 assert(ifstream("cache/type.rgba",ios::binary).read((char*)atlas.data(),atlas.size()));
 block(atlas);
 Bytes plate(1672*941*4);assert(fread(plate.data(),1,plate.size(),stdin)==plate.size());block(plate);
 Bytes rgb(P*4),first(P*4),last(P*4),delta(P*4);
 for(int n=0;n<450;n++){
  assert(fread(rgb.data(),1,rgb.size(),stdin)==rgb.size());
  auto const& ref=n%30?last:first;
  for(int i=0;i<P;i++)for(int j=0;j<4;j++){
   unsigned char c=rgb[4*i+j];delta[4*i+j]=c-ref[4*i+j];last[4*i+j]=c;
  }
  if(!n)first=last;
  block(delta);
  if(n%30==29)fprintf(stderr,"%d frames, %ld bytes\n",n+1,ftell(stdout));
 }
}
