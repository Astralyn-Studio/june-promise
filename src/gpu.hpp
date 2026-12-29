#pragma once
#include <GL/glext.h>
#include "finish.hpp"

// WGL compatibility context. The first pass operates at the native field
// spacing; the second reconstructs material and fabric at the output scale.
struct LayerGL{
 PFNGLCREATESHADERPROC createShader{};
 PFNGLSHADERSOURCEPROC source{};
 PFNGLCOMPILESHADERPROC compile{};
 PFNGLGETSHADERIVPROC shaderStatus{};
 PFNGLDELETESHADERPROC deleteShader{};
 PFNGLCREATEPROGRAMPROC createProgram{};
 PFNGLATTACHSHADERPROC attach{};
 PFNGLLINKPROGRAMPROC link{};
 PFNGLGETPROGRAMIVPROC programStatus{};
 PFNGLDELETEPROGRAMPROC deleteProgram{};
 PFNGLUSEPROGRAMPROC use{};
 PFNGLGETUNIFORMLOCATIONPROC loc{};
 PFNGLUNIFORM1IPROC integer{};
 PFNGLUNIFORM4FPROC vector4{};
 PFNGLACTIVETEXTUREPROC active{};
 PFNGLGENFRAMEBUFFERSPROC genFbo{};
 PFNGLBINDFRAMEBUFFERPROC bindFbo{};
 PFNGLFRAMEBUFFERTEXTURE2DPROC mount{};
 PFNGLCHECKFRAMEBUFFERSTATUSPROC status{};
 PFNGLDELETEFRAMEBUFFERSPROC deleteFbo{};
 GLuint sun=0,finish=0,fb=0,tex[10]{};
 int width=0,generation=-1;
 uint64_t stamp=0,geometry=0;
 double clock=-1;
 bool initialized=false;
 struct Four{float x,y,z,w;};
 int firstRay=0,endRay=0;
 std::vector<Four> rays;
 june::Bytes ink;
 template<class T>bool fetch(T& fn,const char* key){
  auto p=wglGetProcAddress(key);auto n=reinterpret_cast<uintptr_t>(p);
  if(n<=3||n==UINTPTR_MAX)return false;
  memcpy(&fn,&p,sizeof(fn));return true;
 }
 GLuint make(const char* code){
  GLuint s=createShader(GL_FRAGMENT_SHADER);
  source(s,1,&code,nullptr);compile(s);
  int ok=0;shaderStatus(s,GL_COMPILE_STATUS,&ok);
  if(!ok){deleteShader(s);return 0;}
  GLuint p=createProgram();attach(p,s);deleteShader(s);link(p);
  programStatus(p,GL_LINK_STATUS,&ok);
  if(!ok){deleteProgram(p);return 0;}
  return p;
 }
 bool init(){
#define JP(fn,key) if(!fetch(fn,"gl" #key))return false
  JP(createShader,CreateShader);JP(source,ShaderSource);JP(compile,CompileShader);
  JP(shaderStatus,GetShaderiv);JP(deleteShader,DeleteShader);JP(createProgram,CreateProgram);
  JP(attach,AttachShader);JP(link,LinkProgram);JP(programStatus,GetProgramiv);
  JP(deleteProgram,DeleteProgram);JP(use,UseProgram);JP(loc,GetUniformLocation);
  JP(integer,Uniform1i);JP(vector4,Uniform4f);JP(active,ActiveTexture);
  JP(genFbo,GenFramebuffers);JP(bindFbo,BindFramebuffer);JP(deleteFbo,DeleteFramebuffers);
  JP(mount,FramebufferTexture2D);JP(status,CheckFramebufferStatus);
#undef JP
  GLint units=0;glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&units);
  if(units<6)return false;
  sun=make(R"GLSL(#version 120
uniform sampler2D base, aperture, leaf, wind;
uniform vec4 beam;
vec4 field(float x){return texture2D(wind,vec2((floor(x)+.5)/512.,.5));}
void main(){
 vec2 uv=gl_TexCoord[0].xy;
 vec3 c=texture2D(base,uv).rgb*255.;
 vec3 ray=texture2D(aperture,uv).xyz;
 if(ray.z>0. && beam.a>0.){
  vec4 u=field(ray.x),v=field(ray.y);
  vec2 p=clamp(ray.xy+vec2(v.x,u.y),0.,511.);
  float light=texture2D(leaf,(p+.5)/512.).r;
  float d=.105+.895*smoothstep(.481,.612,light);
  float k=ray.z*(1.-beam.a*(1.-d))*u.z*field(dot(ray.xy,vec2(.014,.004))/.024).w;
  vec3 room=clamp((255.-c)*vec3(.012,.011,.009),0.,1.);
  c+=(vec3(96.,102.,56.)+.045*c)*beam.rgb*k*room;
 }
 gl_FragColor=vec4(c/255.,1.);
}
)GLSL");
  finish=make(R"GLSL(#version 120
uniform sampler2D irradiance, paper, pane, fabric, warp, chalk;
uniform vec4 size, tint, opacity;
vec3 writeInk(vec3 c,float a){
 float warm=clamp((c.r-28.)/150.,0.,1.)*clamp((c.g-c.b+10.)/20.,0.,1.);
 return mix(c,vec3(245.,240.,239.)+vec3(10.,7.,-29.)*warm,a);
}
void main(){
 vec2 uv=gl_TexCoord[0].xy, px=uv*size.xy;
 // The bottom of the rectangular upload overlaps the back row of desks.
 // Start the room pass one bilinear tap before the first desktop (y=566).
 // There is no glazing here. Cloth still composites over either receiver.
 bool inPane=all(lessThan(px,size.zw));
 vec3 c;
 if(inPane && uv.y*941.<565.){
  c=texture2D(pane,px/size.zw).rgb*255.;
 }else{
  c=texture2D(irradiance,uv).rgb*255.;
  float change=(texture2D(paper,uv).r*255.-128.)*min(1.,(60.+2.*c.g)/256.);
  c=clamp(c+sign(change)*floor(abs(change)),0.,255.);
  vec4 ink=texture2D(chalk,uv);
  c=writeInk(writeInk(c,ink.r*opacity.x),ink.a*opacity.y);
 }
 if(inPane){
  vec2 camera=(px-.5)*vec2(1672.,941.)/size.xy;
  vec3 motion=texture2D(warp,vec2((camera.y+.5)/576.,.5)).rgb;
  float dx=motion.x,dy=motion.y,b=motion.z;
  vec2 p=vec2((camera.x-dx*min(1.,camera.x*.014))*(1.+.045*b),
              camera.y+dy*.34+(dy*.0023+.024*b)*camera.x);
  if(all(greaterThanEqual(p,vec2(0.))) && all(lessThan(p,vec2(383.56,575.56)))){
   float a=texture2D(fabric,p/vec2(384.,576.)+.5/vec2(882.,1322.)).r;
   c=mix(c,min(vec3(255.),tint.rgb*(.968+.0018*dx+.049*b)),a*255./256.);
  }
 }
 gl_FragColor=vec4(c/255.,1.);
}
)GLSL");
  if(!sun||!finish)return false;
  genFbo(1,&fb);glGenTextures(10,tex);
  return fb&&glGetError()==GL_NO_ERROR;
 }
 void close(){
  if(sun)deleteProgram(sun);
  if(finish)deleteProgram(finish);
  if(fb)deleteFbo(1,&fb);
  glDeleteTextures(10,tex);*this=LayerGL{};
 }
 void bind(int unit,int slot){active(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,tex[slot]);}
 void alloc(int slot,int w,int h,GLint internal,GLenum fmt,GLenum type,const void* data,bool linear=false){
  bind(0,slot);
  for(auto p:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,p,linear?GL_LINEAR:GL_NEAREST);
  for(auto p:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,p,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,fmt,type,data);
 }
 void inputs(GLuint p,int start,std::initializer_list<const char*> keys){
  int n=0;use(p);
  for(auto k:keys){bind(n,start+n);integer(loc(p,k),n);++n;}
  active(GL_TEXTURE0);
 }
 void quad(bool flip){
  glBegin(GL_QUADS);
  glTexCoord2f(0,flip);glVertex2f(-1,-1);
  glTexCoord2f(1,flip);glVertex2f(1,-1);
  glTexCoord2f(1,!flip);glVertex2f(1,1);
  glTexCoord2f(0,!flip);glVertex2f(-1,1);glEnd();
 }
 bool draw(const june::Film& film,const june::light::Atmosphere& a,const june::light::Finish& f,
           const june::Bytes& image,double utc,june::View v,float fade,float alpha){
  using namespace june::light;
  int w=f.width,h=f.height,wx=w*GW/W,wy=h*GH/H;
  glPixelStorei(GL_UNPACK_ALIGNMENT,1);
  if(!initialized){
   alloc(0,W,H,GL_RGBA8,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
   alloc(1,W,H,GL_RGBA32F,GL_RGBA,GL_FLOAT,nullptr);
   alloc(2,512,512,GL_R32F,GL_RED,GL_FLOAT,a.leaf.data(),true);
   alloc(3,512,1,GL_RGBA32F,GL_RGBA,GL_FLOAT,nullptr);
   alloc(4,W,H,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,nullptr,true);
   alloc(7,882,1322,GL_R8,GL_RED,GL_UNSIGNED_BYTE,film.cloth.data(),true);
   alloc(8,576,1,GL_RGBA32F,GL_RGBA,GL_FLOAT,nullptr,true);
   bindFbo(GL_FRAMEBUFFER,fb);mount(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[4],0);
   if(status(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return false;
   bindFbo(GL_FRAMEBUFFER,0);
   initialized=true;
  }
  if(width!=w){
   width=w;generation=-1;
   alloc(5,w,h,GL_R8,GL_RED,GL_UNSIGNED_BYTE,f.detail.data());
   alloc(6,wx,wy,GL_RGBA8,GL_BGRA,GL_UNSIGNED_BYTE,nullptr,true);
  }
  if(generation!=f.generation){
   generation=f.generation;
   ink.assign(size_t(w)*h*2,0);
   for(auto d:f.prior.ink)ink[d.p/2]=uint8_t(d.a*255+.5f);
   for(auto d:f.chalk.ink)ink[d.p/2+1]=uint8_t(d.a*255+.5f);
   alloc(9,w,h,GL_LUMINANCE8_ALPHA8,GL_LUMINANCE_ALPHA,GL_UNSIGNED_BYTE,ink.data(),true);
  }
  if(stamp!=a.revision||utc!=clock){
   bind(0,0);
   if(!stamp||a.ambientId!=baseId){
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,W,H,GL_BGRA,GL_UNSIGNED_BYTE,image.data());baseId=a.ambientId;
   }else if(utc!=clock){
    glPixelStorei(GL_UNPACK_ROW_LENGTH,W);
    glTexSubImage2D(GL_TEXTURE_2D,0,1050,146,67,67,GL_BGRA,GL_UNSIGNED_BYTE,&image[4*(146*W+1050)]);
    glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
   }
   if(a.wasVisible&&geometry!=a.geometryId){
    geometry=a.geometryId;
    // Include the previous footprint to clear vanished light. First upload
    // initializes the complete texture, even on a new desktop context.
    if(rays.empty()){rays.resize(N);endRay=H;}
    std::fill(rays.begin()+firstRay*W,rays.begin()+endRay*W,Four{});
    int top=H,bottom=0;
    for(auto q:a.rays){
     int row=q.p/(4*W);
     top=std::min(top,row);bottom=std::max(bottom,row+1);
     rays[q.p/4]={q.u,q.v,q.weight,0};
    }
    int y=std::min(top,firstRay),rows=std::max(bottom,endRay)-y;
    bind(0,1);glTexSubImage2D(GL_TEXTURE_2D,0,0,y,W,rows,GL_RGBA,GL_FLOAT,rays.data()+y*W);
    firstRay=top;endRay=bottom;
   }
   bind(0,3);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,512,1,GL_RGBA,GL_FLOAT,a.forces);
   bindFbo(GL_FRAMEBUFFER,fb);glViewport(0,0,W,H);
   inputs(sun,0,{"base","aperture","leaf","wind"});
   auto b=a.sunRGB;vector4(loc(sun,"beam"),b.r,b.g,b.b,a.wasVisible?a.foliage:0);
   quad(false);bindFbo(GL_FRAMEBUFFER,0);
   stamp=a.revision;clock=utc;
  }
  bind(0,6);glPixelStorei(GL_UNPACK_ROW_LENGTH,w);
  glTexSubImage2D(GL_TEXTURE_2D,0,0,0,wx,wy,GL_BGRA,GL_UNSIGNED_BYTE,f.canvas.data());
  glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
  Four warp[GH];
  for(int j=0;j<GH;j++)warp[j]={a.pane.offsetX[j],a.pane.offsetY[j],a.pane.twist[j],0};
  bind(0,8);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,GH,1,GL_RGBA,GL_FLOAT,warp);
  glPixelStorei(GL_UNPACK_ALIGNMENT,4);
  glViewport(v.x,v.y,v.w,v.h);glClear(GL_COLOR_BUFFER_BIT);
  inputs(finish,4,{"irradiance","paper","pane","fabric","warp","chalk"});
  auto c=a.pane.fabric;
  vector4(loc(finish,"size"),w,h,wx,wy);vector4(loc(finish,"tint"),c.r,c.g,c.b,0);
  vector4(loc(finish,"opacity"),(1-fade)*alpha,fade*alpha,0,0);
  quad(true);use(0);
  return glGetError()==GL_NO_ERROR;
 }
 uint64_t baseId=0;
};
