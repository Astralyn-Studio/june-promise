#pragma once
#include <GL/gl.h>
#include "core.hpp"
#include "scaler.hpp"
#include "gpu.hpp"
struct Presenter {
 LayerGL layers;
 int preference=-1,maxTexture=0;
 std::string adapter;
 bool softwareGL=false,simulateInitFailure=false;
 Scaler scale;
 HWND window{}; HDC dc{}; HGLRC rc{}; GLuint tex{};
 BITMAPINFO bitmap{}; int width=0,height=0;
 std::string driver="GDI";
 void setup(HWND hwnd,int w,int h,int backend){
  maxTexture=0;preference=backend;adapter.clear();softwareGL=false;
  width=w;height=h;window=hwnd;dc=GetDC(hwnd);
  auto& bi=bitmap.bmiHeader;
  bi.biSize=sizeof(bi);bi.biWidth=w;bi.biHeight=-h;
  bi.biPlanes=1;bi.biBitCount=32;bi.biCompression=BI_RGB;
  if(!dc||backend==2)return;
  PIXELFORMATDESCRIPTOR fmt={};
  fmt.nSize=sizeof(fmt);fmt.nVersion=1;fmt.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
  fmt.iPixelType=PFD_TYPE_RGBA;fmt.cColorBits=24;
  if(!GetPixelFormat(dc)){
   int id=ChoosePixelFormat(dc,&fmt);
   if(!id||!SetPixelFormat(dc,id,&fmt))return;
  }
  rc=wglCreateContext(dc);
  if(!rc||!wglMakeCurrent(dc,rc)){dropGL();return;}
  GLint maxSize=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxSize);maxTexture=maxSize;
  if(maxSize<std::max(w,h)){dropGL();return;}
  glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,0x80E1,GL_UNSIGNED_BYTE,nullptr);
  if(glGetError()!=GL_NO_ERROR){dropGL();return;}
  glEnable(GL_TEXTURE_2D);
  const auto* name=glGetString(GL_RENDERER);
  const auto* version=glGetString(GL_VERSION);
  if(!name||!version){dropGL();return;}
  adapter=std::string((const char*)name)+" / "+(const char*)version;
  for(auto key:{"llvmpipe","softpipe","GDI Generic","Software Rasterizer","Microsoft Basic","SwiftShader"})
   if(adapter.find(key)!=std::string::npos)softwareGL=true;
  if((!backend&&softwareGL)||maxSize<1920||simulateInitFailure||!layers.init()){dropGL();return;}
  driver="GL layers "+adapter;
 }
 void dropGL(){
  if(rc){
   if(wglMakeCurrent(dc,rc)){
    layers.close();releasePanel();
    if(tex)glDeleteTextures(1,&tex);
    wglMakeCurrent(nullptr,nullptr);
   }else layers=LayerGL{};
   wglDeleteContext(rc);
  }
  tex=panel=0;pw=ph=0;
  rc=nullptr;driver="GDI";
 }
 GLuint panel=0;int pw=0,ph=0;
 void releasePanel(){
  if(rc&&panel)glDeleteTextures(1,&panel);
  panel=0;pw=ph=0;std::vector<uint32_t>().swap(patch);
 }
 std::vector<uint32_t> patch;
 void refresh(const uint32_t* data,int w,int h,const std::vector<june::View>& updates){
  for(const auto& r:updates){
   if(!r.w||!r.h)continue;
   patch.resize(r.w*r.h);
   for(int i=0;i<r.h;i++)memcpy(patch.data()+i*r.w,data+(r.y+i)*w+r.x,r.w*4);
   bitmap.bmiHeader.biWidth=r.w;bitmap.bmiHeader.biHeight=-r.h;
   SetDIBitsToDevice(dc,r.x,r.y,r.w,r.h,0,0,0,r.h,patch.data(),&bitmap,DIB_RGB_COLORS);
  }
  (void)h;
 }
 void select(int backend){
  if(backend==preference)return;
  close();setup(window,width,height,backend);
 }
 bool rebind=false;
 bool current(){
  if(rebind&&rc&&wglGetCurrentContext()==rc)wglMakeCurrent(nullptr,nullptr);
  rebind=false;
  if(rc&&wglGetCurrentContext()!=rc&&!wglMakeCurrent(dc,rc))dropGL();
  return rc!=nullptr;
 }
 void composite(const uint32_t* data,int a,int b,int w,int h,bool fill=false){
  auto v=june::fit(w,h);
  if(fill){
   int wide=std::max(w,(h*16+8)/9),high=std::max(h,(w*9+15)/16);
   v={(w-wide)/2,(h-high)/2,wide,high};
  }
  if(rc){
   if(!panel)glGenTextures(1,&panel);
   glBindTexture(GL_TEXTURE_2D,panel);
   if(a!=pw||b!=ph){
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,a,b,0,0x80E1,GL_UNSIGNED_BYTE,nullptr);
    pw=a;ph=b;
   }
   glClear(GL_COLOR_BUFFER_BIT);glViewport(v.x,h-v.h-v.y,v.w,v.h);
   glTexSubImage2D(GL_TEXTURE_2D,0,0,0,a,b,0x80E1,GL_UNSIGNED_BYTE,data);
   glBegin(GL_QUADS);
   glTexCoord2f(0,0);glVertex2f(-1,1);glTexCoord2f(1,0);glVertex2f(1,1);
   glTexCoord2f(1,1);glVertex2f(1,-1);glTexCoord2f(0,1);glVertex2f(-1,-1);
   glEnd();glBindTexture(GL_TEXTURE_2D,tex);
   if(glGetError()==GL_NO_ERROR&&SwapBuffers(dc))return;
   releasePanel();dropGL();
  }
  if(v.y>0){PatBlt(dc,0,0,w,v.y,BLACKNESS);PatBlt(dc,0,v.y+v.h,w,h-v.y-v.h,BLACKNESS);}
  if(v.x>0){PatBlt(dc,0,v.y,v.x,v.h,BLACKNESS);PatBlt(dc,v.x+v.w,v.y,w-v.x-v.w,v.h,BLACKNESS);}
  bitmap.bmiHeader.biWidth=a;bitmap.bmiHeader.biHeight=-b;
  if(a==v.w&&b==v.h)SetDIBitsToDevice(dc,v.x,v.y,a,b,0,0,0,b,data,&bitmap,DIB_RGB_COLORS);
  else StretchDIBits(dc,v.x,v.y,v.w,v.h,0,0,a,b,data,&bitmap,DIB_RGB_COLORS,SRCCOPY);
 }
 void close(){dropGL();if(dc)ReleaseDC(window,dc);dc=nullptr;}
 void present(const june::Bytes& data,int w,int h,bool force){
  if(!dc||!w||!h)return;
  auto v=june::fit(w,h);

  if(rc){
   glClearColor(.035f,.075f,.09f,1);glClear(GL_COLOR_BUFFER_BIT);
   glViewport(v.x,h-v.h-v.y,v.w,v.h);
   glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,0x80E1,GL_UNSIGNED_BYTE,data.data());
   glBegin(GL_QUADS);
   glTexCoord2f(0,0);glVertex2f(-1,1);glTexCoord2f(1,0);glVertex2f(1,1);
   glTexCoord2f(1,1);glVertex2f(1,-1);glTexCoord2f(0,1);glVertex2f(-1,-1);
   glEnd();
   if(glGetError()==GL_NO_ERROR&&SwapBuffers(dc))return;
   dropGL();
  }
  if(v.y>0){PatBlt(dc,0,0,w,v.y,BLACKNESS);PatBlt(dc,0,v.y+v.h,w,h-v.y-v.h,BLACKNESS);}
  if(v.x>0){PatBlt(dc,0,v.y,v.x,v.h,BLACKNESS);PatBlt(dc,v.x+v.w,v.y,w-v.x-v.w,v.h,BLACKNESS);}
  scale.sample(data,width,height,v.w,v.h,force,[&](int x,int y,int a,int b,const void* pixels){
   bitmap.bmiHeader.biWidth=a;bitmap.bmiHeader.biHeight=-b;
   SetDIBitsToDevice(dc,v.x+x,v.y+y,a,b,0,0,0,b,pixels,&bitmap,DIB_RGB_COLORS);
  });
 }
};
