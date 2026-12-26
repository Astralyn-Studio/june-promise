// Remove transmitted details from the moving fabric. Keep the painted turnback and the blue seam.
float cutL(float y){
 static const pair<float,float> curve[]={{0,39},{54,39},{114,36},{156,37},{200,43},{259,62},{330,86},{403,108},{466,124},{501,128},{522,129},{610,131}};
 for(int j=1;j<12;j++)if(y<=curve[j].first){
 auto [a,b]=curve[j-1];auto [c,d]=curve[j];return mix(b,d,(y-a)/(c-a));}
 return 131;
}
void recover(){
 for(int y=18;y<598;y++)for(int x=0;x<373;x++){
 int i=id(x,y);if(drape[i]<=.001)continue;
 bool l=x<174;
 float edge=l?cutL(y):min(334.f,311.f+(y-151)*.165f)+max(0,y-354)*.19f;
 float u=x-edge;
 float crease=44+12*sin(.009f*(y-236))-.094f*max(y-410,0);
 float blend=l?smooth(300,365,y)*smooth(crease+3,crease-3,x):0;
 float luminous=sin(.113f*x+.011f*y)+.54f*sin(.248f*x-.005f*y);
 float band=smooth(523,526,y+x*.091)-smooth(540,542,y+x*.091)+.62f*smooth(581,585,y+.13f*x);
 float satin=16*luminous+29*band+14*smooth(415,565,y)+5*cos(.474f*x-.007f*y);
 P voile={211+satin,215+satin*.82f,249+satin*.24f};
 P p=original[i];
 if(l&&y>=117&&y<=170){
 float f=y-.39f*x;
 p=mix(p,mix(at(original,x,116+.39f*x),at(original,x,148+.39f*x),smooth(116,148,f)),smooth(116,122,f)*smooth(148,140,f));
 }
 if(!l&&x>313&&y>242&&y<445){
 for(int v:{277,340,419})if(abs(y-v)<=17){
  auto slope=v==419?.235f:.101f;
  auto along=[&](int Y){
    float edge=min(334.f,311.f+(Y-151)*.165f)+max(0,Y-354)*.19f;
    return at(original,min(edge-4,x+slope*(Y-y)),Y);
  };
  p=mix(p,mix(along(v-17),along(v+17),(y-v+17)/34.f),smooth(313,319,x)*smooth(17,9,abs(y-v)));
 }
 }
 if(l&&u>-4&&y>46&&y<504)p=mix(p,at(original,edge-4,y),.93f*smooth(-4,0,u));
 if(!l&&u>-5&&y>181&&y<466){
 float clearance=min({abs(y-277),abs(y-340),abs(y-419)});
 p=mix(p,at(original,edge-5,y),.95f*smooth(-5,1,u)*smooth(9,16,clearance));
 }
 if(!l&&x<260&&y>169)p=at(original,max(258,x),y);
 p=mix(p,voile,blend);
 float white=smooth(234,255,p.r);
 p=p+P{8,6,1}*(1-white);
 cloth[i]=p;
 }
}
float creaseAt(float y){return 44+12*sin(.009f*(y-236))-.094f*max(y-410.f,0.f);}
struct Node{float x,y,shade,alpha;};
struct Record{float maxX=0,dx=0,dy=0,minJ=100,anchor=0,middle=0;} stats[2];
void textile(Img& frame,Wind& w,int k){
 constexpr int nx=63,ny=151,h=4;
 Node grid[ny][nx];
 int x0=k?210:-94; float rail=k?157:44,drop=k?375:510;
 auto& rec=stats[k];rec=Record{};
 for(int i=0;i<nx;i++){
  float x=x0+h*i,oldz=0,olddx=0,shorten=0;
  for(int j=0;j<ny;j++){
   float y=12+h*j;
   float v=max(0.f,(y-rail)/drop),u=(x-(k?282.f:13.f)-(k?39:56)*v)/(k?92:132);
   float on=smooth(0,.43,v), tip=smooth(.38,1.06,v);
   float when=w.time-.32f*v-.095f*u;
   float a=shoulder[k].read(when),b=hem[k].read(when-.18f*v);
   float q=mix(a,b,tip), phase=4*w.t-6.1f*v+.98f*k-1.32f*u;
   float ripple=sin(phase)+.42f*sin(7*w.t-9.3f*v+2.55f*u+.71f*k);
   float pleat=sin(19*u-.65f*sin(phase)+v*1.7f);
   float wave=sin(v*3.1415926f);
   float tension=v*on*(.64f+q);
   float dx=on*((k?48:71)*q*v*(1+.112f*u)+(k?17:22)*a*wave+
       (k?4.f:6.1f)*v*ripple*(.55f+q)+v*pleat*(.66f+q));
   // Projected depth consumes vertical length. Integrate along each warp yarn from the fixed rod.
   float z=on*((k?54:74)*a*wave+(k?53:65)*v*b+3.9f*q*pleat+3*tension*ripple);
   float d=(dx-olddx)*(dx-olddx)+(z-oldz)*(z-oldz);
   shorten+=h-sqrtf(max(7.f,h*h-d));oldz=z;olddx=dx;
   float lift=shorten+tip*(q*(k?10:16)*(1+.52f*u)+tension*3.5f*sin(phase-1.2f));
   float opacity=(k?.948f:.897f)+.041f*pleat-.026f*q;
   float glint=on*(6.5f*pleat+q*(8.f+5.2f*sin(phase)));
   grid[j][i]={x+dx,y-lift,glint,opacity};
   if(y<=rail)rec.anchor=max(rec.anchor,abs(dx)+abs(lift));
   if(j==(k?125:130)&&i==(k?29:41)){rec.dx=dx;rec.dy=lift;}
   if(j==(k?83:69)&&i==(k?23:32))rec.middle=dx;
  }
 }
 for(int j=0;j<ny-1;j++)for(int i=0;i<nx-1;i++){
  int x=x0+h*i,y=12+h*j;
  if(x>(k?372:136))continue;
  for(int s:{0,1}){
   int sign=1-2*s;
   Node A=grid[j+s][i+s],B=grid[j+s][i+1-s],C=grid[j+1-s][i+s];
   float X=B.x-A.x,Y=B.y-A.y,U=C.x-A.x,V=C.y-A.y,D=X*V-U*Y;
   rec.minJ=min(rec.minJ,D/(h*h));
   for(int py=ceilf(min({A.y,B.y,C.y}));py<=max({A.y,B.y,C.y});py++)
   for(int px=max(0,int(ceilf(min({A.x,B.x,C.x}))));px<=max({A.x,B.x,C.x});px++){
    float a=((px-A.x)*V-(py-A.y)*U)/D,b=((py-A.y)*X-(px-A.x)*Y)/D;
    if(a<-.00001||b<-.00001||a+b>1.00001)continue;
    float tx=x+(s+sign*a)*h,ty=y+(s+sign*b)*h;
    // Continue the cloth past the left edge, with a gently scalloped border.
    float mirror=tx<0?-tx*.453f:tx;
    if(tx<0)ty-=smooth(0,-45,tx)*(4+5*sin(.065f*tx))*smooth(300,530,ty);
    float alpha=at(drape,mirror,ty);
    if(alpha<.001)continue;
    rec.maxX=max(rec.maxX,float(px));
    float light=A.shade+a*(B.shade-A.shade)+b*(C.shade-A.shade);
    float normal=(U*sign/h);
    light+=7*normal;
    int index=id(px,py);P bg=frame[index];
    float op=A.alpha+a*(B.alpha-A.alpha)+b*(C.alpha-A.alpha);
    op=mix(1.f,op,smooth(rail,rail+80,ty));
    float rim=smooth(.86,.34,alpha);
    // A cool valley and the slim, sunlit edge of the nearest fold.
    float r=tx-creaseAt(ty);
    if(k==0)light+=(15*expf(-.024f*r*r)-12*expf(-.013f*(r+10)*(r+10)))*smooth(235,356,ty);
    
    P col=at(cloth,mirror,ty)+P{1,.83,.35}*(light+rim*14);
    frame[index]=mix(bg,col,alpha*op);
   }
  }
 }
}
