#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "assets/SampTextureCatalog.h"
#include "core/PlayerController.h"
#include "world/CityLayout.h"
#include "ui/HudModel.h"
#include <array>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <cstdio>
#include <utility>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "Venturas", __VA_ARGS__)
namespace {
using namespace venturas;
struct V3 { float x,y,z; };
V3 add(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
V3 sub(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
V3 mul(V3 a,float s){return{a.x*s,a.y*s,a.z*s};}
float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V3 norm(V3 a){float l=std::sqrt(std::max(0.000001f,dot(a,a)));return mul(a,1.0f/l);}
struct Vertex { float x,y,z,w,u,v; };
struct Renderer {
 EGLDisplay display=EGL_NO_DISPLAY; EGLSurface surface=EGL_NO_SURFACE; EGLContext context=EGL_NO_CONTEXT;
 AAssetManager* assets=nullptr; int width=0,height=0;
 GLuint program=0,vao=0,vbo=0,worldVbo=0,skyTexture=0,hudRadarTexture=0,hudFistTexture=0,hudNorthTexture=0; std::array<GLuint,49> weaponTextures{}; std::array<GLint,kSampTextureCatalog.size()> worldFirst{}; std::array<GLsizei,kSampTextureCatalog.size()> worldCount{}; bool worldBuilt=false; GLint texLoc=-1,useTexLoc=-1,colorLoc=-1,useSkyLoc=-1,skyRightLoc=-1,skyUpLoc=-1,skyForwardLoc=-1,skyAspectLoc=-1,screenSpaceLoc=-1,cameraPosLoc=-1,cameraRightLoc=-1,cameraUpLoc=-1,cameraForwardLoc=-1,viewAspectLoc=-1;
 std::array<GLuint,kSampTextureCatalog.size()> textures{};
 std::array<bool,kSampTextureCatalog.size()> textureReady{};
 CityLayout city; PlayerController controller; PlayerState player; HudModel hud;
 bool joystick=false,cameraDrag=false,sprint=false; float sprintEnergy=100.0f; int joystickPointer=-1,cameraPointer=-1; float joyX=0,joyY=0,joyOriginX=0,joyOriginY=0,cameraLastX=0,cameraLastY=0,cameraYaw=0.0f,cameraPitch=0.16f; double lastTime=0,previousFrameTime=0;
};
GLuint shader(GLenum type,const char* src){
 GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);
 GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024]{};glGetShaderInfoLog(s,1024,nullptr,log);LOGE("shader compile: %s",log);}return s;
}
bool loadTexture(Renderer&r,size_t i){
 const char* file=kSampTextureCatalog[i].file.data();
 AAsset* a=AAssetManager_open(r.assets,file,AASSET_MODE_BUFFER);
 if(!a){LOGE("Missing packaged SA texture: %s",file);return false;}
 const off_t len=AAsset_getLength(a);std::vector<unsigned char> bytes(static_cast<size_t>(len));
 const int got=AAsset_read(a,bytes.data(),bytes.size());AAsset_close(a);
 if(got<=0){LOGE("Cannot read texture %s",file);return false;}
 int w=0,h=0,n=0;unsigned char* pixels=stbi_load_from_memory(bytes.data(),got,&w,&h,&n,4);
 if(!pixels){LOGE("PNG decode failed: %s",file);return false;}
 glGenTextures(1,&r.textures[i]);glBindTexture(GL_TEXTURE_2D,r.textures[i]);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 GLint extCount=0;glGetIntegerv(GL_NUM_EXTENSIONS,&extCount);bool hasAniso=false;
 for(GLint ei=0;ei<extCount;++ei){const char* ex=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,static_cast<GLuint>(ei)));if(ex&&std::strcmp(ex,"GL_EXT_texture_filter_anisotropic")==0){hasAniso=true;break;}}
 if(hasAniso){GLfloat maxAniso=1.0f;glGetFloatv(0x84FF,&maxAniso);glTexParameterf(GL_TEXTURE_2D,0x84FE,std::min(maxAniso,8.0f));}
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(pixels);r.textureReady[i]=true;
 LOGE("Loaded SA texture %s (%dx%d)",file,w,h);return true;
}
bool loadSkyTexture(Renderer&r){
 AAsset* a=AAssetManager_open(r.assets,"sky/realistic_day_cumulus.png",AASSET_MODE_BUFFER);
 if(!a){LOGE("Missing CC0 sky panorama");return false;}
 const off_t len=AAsset_getLength(a);std::vector<unsigned char> bytes(static_cast<size_t>(len));
 const int got=AAsset_read(a,bytes.data(),bytes.size());AAsset_close(a);
 if(got<=0){LOGE("Cannot read sky panorama");return false;}
 int w=0,h=0,n=0;unsigned char* pixels=stbi_load_from_memory(bytes.data(),got,&w,&h,&n,4);
 if(!pixels||w<2||h<2){if(pixels)stbi_image_free(pixels);LOGE("Sky panorama decode failed");return false;}
 glGenTextures(1,&r.skyTexture);glBindTexture(GL_TEXTURE_2D,r.skyTexture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 GLint extCount=0;glGetIntegerv(GL_NUM_EXTENSIONS,&extCount);bool hasAniso=false;
 for(GLint ei=0;ei<extCount;++ei){const char* ex=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,static_cast<GLuint>(ei)));if(ex&&std::strcmp(ex,"GL_EXT_texture_filter_anisotropic")==0){hasAniso=true;break;}}
 if(hasAniso){GLfloat maxAniso=1.0f;glGetFloatv(0x84FF,&maxAniso);glTexParameterf(GL_TEXTURE_2D,0x84FE,std::min(maxAniso,8.0f));}
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(pixels);
 LOGE("Loaded CC0 sky panorama (%dx%d)",w,h);return true;
}
bool loadHudSprite(Renderer&r,const char*path,GLuint&texture){
 AAsset*a=AAssetManager_open(r.assets,path,AASSET_MODE_BUFFER);
 if(!a){LOGE("Missing GTA HUD sprite: %s",path);return false;}
 const off_t len=AAsset_getLength(a);std::vector<unsigned char>bytes(static_cast<size_t>(len));
 const int got=AAsset_read(a,bytes.data(),bytes.size());AAsset_close(a);
 if(got<=0)return false;
 int w=0,h=0,n=0;unsigned char*pixels=stbi_load_from_memory(bytes.data(),got,&w,&h,&n,4);
 if(!pixels)return false;
 glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 stbi_image_free(pixels);LOGE("Loaded original GTA HUD sprite %s (%dx%d)",path,w,h);return true;
}
bool init(Renderer&r,ANativeWindow*window){
 r.display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(r.display==EGL_NO_DISPLAY||!eglInitialize(r.display,nullptr,nullptr))return false;
 const EGLint attrs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
 EGLConfig cfg{};EGLint count=0;eglChooseConfig(r.display,attrs,&cfg,1,&count);if(!count)return false;
 const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};r.context=eglCreateContext(r.display,cfg,EGL_NO_CONTEXT,ca);
 r.surface=eglCreateWindowSurface(r.display,cfg,window,nullptr);
 if(r.context==EGL_NO_CONTEXT||r.surface==EGL_NO_SURFACE||!eglMakeCurrent(r.display,r.surface,r.surface,r.context))return false;
 eglQuerySurface(r.display,r.surface,EGL_WIDTH,&r.width);eglQuerySurface(r.display,r.surface,EGL_HEIGHT,&r.height);
 const char* vs="#version 300 es\nlayout(location=0)in vec4 p;layout(location=1)in vec2 uvIn;uniform int screenSpace;uniform vec3 cameraPosition;uniform vec3 cameraRight;uniform vec3 cameraUp;uniform vec3 cameraForward;uniform float viewAspect;out vec2 uv;void main(){if(screenSpace==1){gl_Position=p;}else{vec3 d=p.xyz-cameraPosition;float z=dot(d,cameraForward);float x=dot(d,cameraRight)/(0.7002*viewAspect);float y=dot(d,cameraUp)/0.7002;float clipZ=((180.0+0.15)/(180.0-0.15))*z-(2.0*180.0*0.15/(180.0-0.15));gl_Position=vec4(x,y,clipZ,z);}uv=uvIn;}";
 const char* fs="#version 300 es\nprecision highp float;in vec2 uv;uniform sampler2D tex;uniform int useTex;uniform int useSky;uniform vec4 tint;uniform vec3 skyRight;uniform vec3 skyUp;uniform vec3 skyForward;uniform float skyAspect;out vec4 outColor;void main(){if(useSky==1){vec2 ndc=uv*2.0-1.0;vec3 d=normalize(skyForward+skyRight*ndc.x*0.7002*skyAspect+skyUp*ndc.y*0.7002);float lon=atan(d.x,d.z);float lat=asin(clamp(d.y,-1.0,1.0));float skyV=clamp(0.5-lat/3.14159265,0.035,0.965);vec2 suv=vec2(lon/6.28318530718+0.5,skyV);outColor=texture(tex,suv);}else{outColor=useTex==1?texture(tex,uv)*tint:tint;}}";
 GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);r.program=glCreateProgram();glAttachShader(r.program,v);glAttachShader(r.program,f);glLinkProgram(r.program);glDeleteShader(v);glDeleteShader(f);
 GLint linked=0;glGetProgramiv(r.program,GL_LINK_STATUS,&linked);if(!linked){LOGE("program link failed");return false;}
 r.texLoc=glGetUniformLocation(r.program,"tex");r.useTexLoc=glGetUniformLocation(r.program,"useTex");r.colorLoc=glGetUniformLocation(r.program,"tint");r.useSkyLoc=glGetUniformLocation(r.program,"useSky");r.skyRightLoc=glGetUniformLocation(r.program,"skyRight");r.skyUpLoc=glGetUniformLocation(r.program,"skyUp");r.skyForwardLoc=glGetUniformLocation(r.program,"skyForward");r.skyAspectLoc=glGetUniformLocation(r.program,"skyAspect");r.screenSpaceLoc=glGetUniformLocation(r.program,"screenSpace");r.cameraPosLoc=glGetUniformLocation(r.program,"cameraPosition");r.cameraRightLoc=glGetUniformLocation(r.program,"cameraRight");r.cameraUpLoc=glGetUniformLocation(r.program,"cameraUp");r.cameraForwardLoc=glGetUniformLocation(r.program,"cameraForward");r.viewAspectLoc=glGetUniformLocation(r.program,"viewAspect");
 glGenVertexArrays(1,&r.vao);glBindVertexArray(r.vao);glGenBuffers(1,&r.vbo);glBindBuffer(GL_ARRAY_BUFFER,r.vbo);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(4*sizeof(float)));
 glEnable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 r.city.generateMediumDistrict();
 int loaded=0;for(size_t i=0;i<r.textures.size();++i)if(loadTexture(r,i))++loaded;
 loadSkyTexture(r);loadHudSprite(r,"hud/radardisc.png",r.hudRadarTexture);loadHudSprite(r,"hud/fist.png",r.hudFistTexture);loadHudSprite(r,"hud/radar_north.png",r.hudNorthTexture);
 for(int id=0;id<=18;++id){char path[64];std::snprintf(path,sizeof(path),"hud/weapons/%d.png",id);loadHudSprite(r,path,r.weaponTextures[id]);}
 for(int id=22;id<=48;++id){char path[64];std::snprintf(path,sizeof(path),"hud/weapons/%d.png",id);loadHudSprite(r,path,r.weaponTextures[id]);}
 LOGE("SA-MP texture count loaded: %d/13",loaded);
 return true;
}
int textureIndex(const std::string&slot){for(size_t i=0;i<kSampTextureCatalog.size();++i)if(kSampTextureCatalog[i].name==slot)return static_cast<int>(i);return -1;}
void quad(std::vector<Vertex>&o,V3 a,V3 b,V3 c,V3 d,float repeatU=1,float repeatV=1){
 auto put=[&](V3 p,float u,float v){o.push_back({p.x,p.y,p.z,1,u,v});};
 put(a,0,0);put(b,repeatU,0);put(c,repeatU,repeatV);
 put(a,0,0);put(c,repeatU,repeatV);put(d,0,repeatV);
}
void plane(std::vector<Vertex>&o,float x,float y,float z,float sx,float sz,float repeatU=1.0f,float repeatV=1.0f){
 const float ru=repeatU>0.0f?repeatU:std::max(1.0f,sx/4);
 const float rv=repeatV>0.0f?repeatV:std::max(1.0f,sz/4);
 const float pu=sx/ru,pv=sz/rv;
 const float x0=x-sx*.5f,x1=x+sx*.5f,z0=z-sz*.5f,z1=z+sz*.5f;
 auto put=[&](V3 p,float u,float v){o.push_back({p.x,p.y,p.z,1,u,v});};
 // Absolute world-space UVs keep the material fixed to the map and continuous across segments.
 put({x0,y,z0},x0/pu,z0/pv);put({x1,y,z0},x1/pu,z0/pv);put({x1,y,z1},x1/pu,z1/pv);
 put({x0,y,z0},x0/pu,z0/pv);put({x1,y,z1},x1/pu,z1/pv);put({x0,y,z1},x0/pu,z1/pv);
}

void box(std::vector<Vertex>&o,float x,float y,float z,float sx,float sy,float sz){
 float x0=x-sx/2,x1=x+sx/2,y0=y,y1=y+sy,z0=z-sz/2,z1=z+sz/2; float tx=std::max(1.0f,sx/4.0f),ty=std::max(1.0f,sy/4.0f),tz=std::max(1.0f,sz/4.0f);
 quad(o,{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{x0,y1,z0},tx,tz);
 quad(o,{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},tx,ty);
 quad(o,{x1,y0,z1},{x0,y0,z1},{x0,y1,z1},{x1,y1,z1},tz,ty);
 quad(o,{x0,y0,z1},{x0,y0,z0},{x0,y1,z0},{x0,y1,z1},tz,ty);
 quad(o,{x1,y0,z0},{x1,y0,z1},{x1,y1,z1},{x1,y1,z0},tz,ty);
}
void treeCross(std::vector<Vertex>&o,float x,float y,float z,float width,float height){
 // Six differently oriented leaf sheets create a fuller, irregular 3-D crown.
 const float w=width*.5f,h=height;
 for(int k=0;k<4;++k){
  const float a=0.785398163f*k+0.19f;
  const float dx=std::cos(a)*w,dz=std::sin(a)*w;
  const float lift=(k%2?0.10f:0.0f)*h;
  quad(o,{x-dx,y+lift,z-dz},{x+dx,y+lift,z+dz},
         {x+dx*.92f,y+h,z+dz*.92f},{x-dx*.92f,y+h,z-dz*.92f});
 }
 // Layered horizontal foliage softens the flat billboard silhouette.
 quad(o,{x-w*.72f,y+h*.34f,z-w*.72f},{x+w*.72f,y+h*.34f,z-w*.72f},
        {x+w*.72f,y+h*.34f,z+w*.72f},{x-w*.72f,y+h*.34f,z+w*.72f});
 quad(o,{x-w*.48f,y+h*.78f,z-w*.48f},{x+w*.48f,y+h*.78f,z-w*.48f},
        {x+w*.48f,y+h*.78f,z+w*.48f},{x-w*.48f,y+h*.78f,z+w*.48f});
}

void branchMesh(std::vector<Vertex>&o,V3 a,V3 b,float radius){
 V3 axis=norm(sub(b,a));V3 ref=std::fabs(axis.y)<0.88f?V3{0,1,0}:V3{1,0,0};
 V3 side=norm(cross(axis,ref)),up=norm(cross(axis,side));
 constexpr int sides=5;
 for(int i=0;i<sides;++i){
  float a0=6.2831853f*i/sides,a1=6.2831853f*(i+1)/sides;
  V3 r0=add(mul(side,std::cos(a0)),mul(up,std::sin(a0)));
  V3 r1=add(mul(side,std::cos(a1)),mul(up,std::sin(a1)));
  V3 p0=add(a,mul(r0,radius)),p1=add(a,mul(r1,radius));
  V3 q0=add(b,mul(r0,radius*0.58f)),q1=add(b,mul(r1,radius*0.58f));
  quad(o,p0,p1,q1,q0);
 }
}
void mountainRange(std::vector<Vertex>&o,float cx,float cz,float length,float peak,float depth,int seed){
 constexpr int nx=64,nz=24;
 auto point=[&](int ix,int iz){
  const float u=static_cast<float>(ix)/nx,v=static_cast<float>(iz)/nz;
  const float along=(u-.5f)*length,across=(v-.5f)*depth;
  const float side=std::fabs(across)/(depth*.5f);
  const float envelope=std::pow(std::max(0.0f,1.0f-side),1.45f);
  // Several independent summits and saddles, not one smooth circular mound.
  float peaks=0.0f;
  for(int p=0;p<5;++p){
   const float center=.09f+p*.205f+.025f*std::sin(seed*1.7f+p*2.1f);
   const float width=.075f+.025f*(.5f+.5f*std::sin(seed+p*3.4f));
   const float q=(u-center)/width;
   const float summit=std::exp(-q*q*1.35f)*(0.58f+.42f*std::sin(seed*2.7f+p*4.1f)*.5f+.21f);
   peaks=std::max(peaks,summit);
  }
  const float ridge=peak*(.12f+.88f*peaks);
  const float crags=(std::sin(u*91.0f+v*47.0f+seed)*2.1f+
                     std::sin(u*173.0f-v*83.0f+seed*3)*1.0f+
                     std::cos(u*39.0f+v*119.0f+seed*7)*1.4f);
  const float terraces=std::sin(u*17.0f+seed)*1.8f+std::cos(v*13.0f+seed)*1.1f;
  const float y=-.24f+std::max(0.0f,envelope*(ridge+crags+terraces));
  return V3{cx+along,y,cz+across};
 };
 for(int z=0;z<nz;++z)for(int x=0;x<nx;++x){
  const V3 a=point(x,z),b=point(x+1,z),c=point(x+1,z+1),d=point(x,z+1);
  auto put=[&](V3 p){o.push_back({p.x,p.y,p.z,1,p.x/19.0f,p.z/19.0f});};
  put(a);put(b);put(c);put(a);put(c);put(d);
 }
}

void bindVertexBuffer(Renderer&r,GLuint buffer){
 glBindBuffer(GL_ARRAY_BUFFER,buffer);
 glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
 glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(4*sizeof(float)));
}
// Upload the district once in absolute world coordinates; the GPU applies the camera transform each frame.
void buildWorld(Renderer&r){
 std::array<std::vector<Vertex>,kSampTextureCatalog.size()> batches;
 const int groundIndex=textureIndex("des_dirtgrassmixbmp");
 if(groundIndex>=0)plane(batches[static_cast<size_t>(groundIndex)],56.0f,-0.14f,42.0f,900.0f,900.0f,120,120);
 for(const auto&e:r.city.elements()){
  int ti=textureIndex(e.materialSlot);if(ti<0)continue;
  auto&out=batches[static_cast<size_t>(ti)];float x=e.center.x,y=e.center.y,z=e.center.z,sx=e.size.x,sy=e.size.y,sz=e.size.z;
  if(e.type==CityElementType::Mountain){
   mountainRange(out,x,z,sx,sy,sz,static_cast<int>(std::fabs(x+z))%17+1);
   continue;
  }
  switch(e.type){
   case CityElementType::Road:
    plane(out,x,y+0.03f,z,sx,sz,std::max(0.01f,sx/22.0f),std::max(0.01f,sz/22.0f));break;
   case CityElementType::Sidewalk:
    plane(out,x,y+0.03f,z,sx,sz,sx>sz?std::max(1.0f,sx/26.0f):1.0f,sx>sz?1.0f:std::max(1.0f,sz/26.0f));break;
   case CityElementType::Grass:plane(out,x,y+0.03f,z,sx,sz,std::max(1.0f,sx/7.0f),std::max(1.0f,sz/7.0f));break;
   case CityElementType::BuildingRoof:plane(out,x,y,z,sx,sz,2,2);break;
   case CityElementType::BuildingWindows:quad(out,{x-sx/2,y-sy/2,z},{x+sx/2,y-sy/2,z},{x+sx/2,y+sy/2,z},{x-sx/2,y+sy/2,z},2,1);break;
   case CityElementType::BuildingLot:box(out,x,y,z,sx,sy,sz);break;
   case CityElementType::TreeTrunk:case CityElementType::PalmTrunk:
    branchMesh(out,{x,y,z},{x,y+sy,z},std::max(sx,sz)*0.5f);break;
   case CityElementType::TreeBranch:
    branchMesh(out,{x,y,z},{x+sx,y+sy,z+sz},0.12f);break;
   case CityElementType::TreeCanopy:treeCross(out,x,y,z,sx,sy);break;
   default:break;
  }
 }
 std::vector<Vertex> combined;
 for(size_t i=0;i<batches.size();++i){
  r.worldFirst[i]=static_cast<GLint>(combined.size());r.worldCount[i]=static_cast<GLsizei>(batches[i].size());
  combined.insert(combined.end(),batches[i].begin(),batches[i].end());
 }
 if(!combined.empty()){glGenBuffers(1,&r.worldVbo);bindVertexBuffer(r,r.worldVbo);glBufferData(GL_ARRAY_BUFFER,combined.size()*sizeof(Vertex),combined.data(),GL_STATIC_DRAW);}
 r.worldBuilt=true;
}
void rect(std::vector<Vertex>&o,float x0,float y0,float x1,float y1,V3 colorDummy){
 (void)colorDummy;
 o.push_back({x0,y0,0,1,0,0});o.push_back({x1,y0,0,1,0,0});o.push_back({x1,y1,0,1,0,0});
 o.push_back({x0,y0,0,1,0,0});o.push_back({x1,y1,0,1,0,0});o.push_back({x0,y1,0,1,0,0});
}
void render(Renderer&r){
 if(r.display==EGL_NO_DISPLAY||!eglMakeCurrent(r.display,r.surface,r.surface,r.context))return;
 const double now=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
 const float dt=r.previousFrameTime>0.0?static_cast<float>(std::clamp(now-r.previousFrameTime,0.0,0.05)):0.016f;
 r.previousFrameTime=now;r.lastTime=now;
 const float moveC=std::cos(r.cameraYaw),moveS=std::sin(r.cameraYaw);
 JoystickInput move{r.joyX*moveC+r.joyY*moveS,-r.joyX*moveS+r.joyY*moveC,r.sprint};
 r.controller.update(r.player,move,static_cast<float>(dt),r.city.collision());
 r.hud.health=std::clamp(r.player.health,0.0f,100.0f);
 r.hud.armour=std::clamp(r.player.armour,0.0f,100.0f);
 r.hud.dollars=r.player.dollars;
 r.sprintEnergy=std::clamp(r.sprintEnergy+(r.sprint&& (std::fabs(r.joyX)+std::fabs(r.joyY)>0.08f)?-24.0f:14.0f)*dt,0.0f,100.0f);
 r.hud.sprint=r.sprintEnergy;
 // Close third-person camera, always anchored to the player and rotated by right-side touch.
 const float cy=std::cos(r.cameraYaw), sy=std::sin(r.cameraYaw);
 V3 target{r.player.position.x,1.25f,r.player.position.z};
 V3 cam{target.x-sy*4.2f, target.y+1.45f+r.cameraPitch*3.2f,target.z-cy*4.2f};
 V3 forward=norm(sub(target,cam)),right=norm(cross({0,1,0},forward)),up=norm(cross(forward,right));
 float aspect=static_cast<float>(r.width)/std::max(1,r.height);
 if(!r.worldBuilt)buildWorld(r);
 // Stylized third-person player: torso, head, legs and arms, with animation sway.
 float px=r.player.position.x,pz=r.player.position.z,walk=std::sin(static_cast<float>(r.lastTime)*9.0f)*0.12f;std::vector<Vertex> solid;
 box(solid,px,0.85f,pz,0.55f,1.0f,0.34f);
 box(solid,px,1.95f,pz,0.42f,0.42f,0.42f);
 box(solid,px-0.16f,0.0f+std::max(0.0f,walk),pz,0.17f,0.75f,0.2f);
 box(solid,px+0.16f,0.0f+std::max(0.0f,-walk),pz,0.17f,0.75f,0.2f);
 glViewport(0,0,r.width,r.height);glClearColor(0.32f,0.52f,0.72f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glUseProgram(r.program);glBindVertexArray(r.vao);bindVertexBuffer(r,r.vbo);glUniform1i(r.texLoc,0);glUniform1i(r.useTexLoc,0);glUniform1i(r.useSkyLoc,0);
 glUniform3f(r.cameraPosLoc,cam.x,cam.y,cam.z);glUniform3f(r.cameraRightLoc,right.x,right.y,right.z);glUniform3f(r.cameraUpLoc,up.x,up.y,up.z);glUniform3f(r.cameraForwardLoc,forward.x,forward.y,forward.z);glUniform1f(r.viewAspectLoc,aspect);
 // Real equirectangular sky panorama; camera rotation changes view, translation does not move the sky.
 if(r.skyTexture){
  const std::vector<Vertex> sky{{-1,-1,0,1,0,0},{1,-1,0,1,1,0},{1,1,0,1,1,1},{-1,-1,0,1,0,0},{1,1,0,1,1,1},{-1,1,0,1,0,1}};
  glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glUniform1i(r.screenSpaceLoc,1);glUniform1i(r.useSkyLoc,1);
  glUniform3f(r.skyRightLoc,right.x,right.y,right.z);glUniform3f(r.skyUpLoc,up.x,up.y,up.z);glUniform3f(r.skyForwardLoc,forward.x,forward.y,forward.z);glUniform1f(r.skyAspectLoc,aspect);
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,r.skyTexture);
  glBufferData(GL_ARRAY_BUFFER,sky.size()*sizeof(Vertex),sky.data(),GL_STATIC_DRAW);glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(sky.size()));
  glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glUniform1i(r.useSkyLoc,0);glUniform1i(r.screenSpaceLoc,0);
 }
 glEnable(GL_DEPTH_TEST);glUniform1i(r.useTexLoc,1);glUniform4f(r.colorLoc,1,1,1,1);glUniform1i(r.screenSpaceLoc,0);
 if(r.worldVbo){bindVertexBuffer(r,r.worldVbo);for(size_t i=0;i<r.worldCount.size();++i)if(r.worldCount[i]>0&&r.textureReady[i]){glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,r.textures[i]);glDrawArrays(GL_TRIANGLES,r.worldFirst[i],r.worldCount[i]);}}
 glUniform1i(r.useTexLoc,0);glUniform4f(r.colorLoc,0.15f,0.20f,0.25f,1);bindVertexBuffer(r,r.vbo);
 if(!solid.empty()){glBufferData(GL_ARRAY_BUFFER,solid.size()*sizeof(Vertex),solid.data(),GL_DYNAMIC_DRAW);glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(solid.size()));}
 auto drawHudSprite=[&](GLuint texture,float x0,float y0,float x1,float y1){
  if(!texture)return;
  const std::vector<Vertex>v{{x0,y0,0,1,0,1},{x1,y0,0,1,1,1},{x1,y1,0,1,1,0},
                              {x0,y0,0,1,0,1},{x1,y1,0,1,1,0},{x0,y1,0,1,0,0}};
  glUniform1i(r.screenSpaceLoc,1);glUniform1i(r.useSkyLoc,0);glUniform1i(r.useTexLoc,1);
  glUniform4f(r.colorLoc,1,1,1,1);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
  glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(v.size()));glUniform1i(r.useTexLoc,0);
 };
 // GTA:SA-style HUD layout: radar bottom-left, weapon icon and status stack top-right.
 glDisable(GL_DEPTH_TEST);glUniform1i(r.screenSpaceLoc,1);
 auto drawHud=[&](const std::vector<Vertex>&v,float cr,float cg,float cb,float ca){
  if(v.empty())return;glUniform4f(r.colorLoc,cr,cg,cb,ca);
  glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(v.size()));
 };
 auto addRect=[&](std::vector<Vertex>&v,float x0,float y0,float x1,float y1){rect(v,x0,y0,x1,y1,{});};
 // Seven-segment digits let the HUD show live cash without a platform-dependent font.
 auto digit=[&](std::vector<Vertex>&v,int n,float x,float y,float w,float h){
  static const unsigned char mask[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
  const float t=w*.17f,mid=y+h*.5f;
  const float seg[7][4]={{x+t,y+h-t,x+w-t,y+h},{x+w-t,mid+t*.15f,x+w, y+h-t},
   {x+w-t,y+t,x+w,mid-t*.15f},{x+t,y,x+w-t,y+t},
   {x, y+t,x+t,mid-t*.15f},{x,y+h-t,x+t,mid+t*.15f},
   {x+t,mid-t*.5f,x+w-t,mid+t*.5f}};
  for(int k=0;k<7;++k)if(mask[n%10]&(1<<k))addRect(v,seg[k][0],seg[k][1],seg[k][2],seg[k][3]);
 };
 std::vector<Vertex> hudv;
 // Top-right cash and classic green health / blue armour strips.
 addRect(hudv,0.665f,0.825f,0.975f,0.925f);
 addRect(hudv,0.675f,0.835f,0.965f,0.915f);
 drawHud(hudv,0.015f,0.018f,0.022f,0.70f);
 hudv.clear();
 int cash=std::max(0,r.hud.dollars),digits=0;int tmp=cash;do{++digits;tmp/=10;}while(tmp>0&&digits<8);
 float dx=0.948f;
 for(int k=0;k<digits;++k){int d=cash%10;cash/=10;dx-=0.026f;digit(hudv,d,dx,0.852f,0.020f,0.050f);}
 drawHud(hudv,0.35f,1.0f,0.42f,1.0f);
 // Health and armour have the original GTA status colours.
 hudv.clear();addRect(hudv,0.675f,0.790f,0.965f,0.817f);addRect(hudv,0.680f,0.795f,0.960f,0.812f);
 addRect(hudv,0.680f,0.795f,0.680f+0.280f*(r.hud.health/100.0f),0.812f);
 drawHud(hudv,0.12f,0.82f,0.20f,0.96f);
 hudv.clear();addRect(hudv,0.675f,0.755f,0.965f,0.782f);addRect(hudv,0.680f,0.760f,0.960f,0.777f);
 addRect(hudv,0.680f,0.760f,0.680f+0.280f*(r.hud.armour/100.0f),0.777f);
 drawHud(hudv,0.18f,0.48f,0.88f,0.96f);
 // SA-MP-style secondary status meters: sprint and underwater breath.
 hudv.clear();
 addRect(hudv,-0.965f,-0.455f,-0.685f,-0.432f);addRect(hudv,-0.960f,-0.450f,-0.690f,-0.437f);
 addRect(hudv,-0.960f,-0.450f,-0.960f+0.270f*(std::clamp(r.hud.sprint,0.0f,100.0f)/100.0f),-0.437f);
 drawHud(hudv,0.86f,0.78f,0.24f,0.95f);
 hudv.clear();
 addRect(hudv,-0.965f,-0.485f,-0.685f,-0.462f);addRect(hudv,-0.960f,-0.480f,-0.690f,-0.467f);
 addRect(hudv,-0.960f,-0.480f,-0.960f+0.270f*(std::clamp(r.hud.breath,0.0f,100.0f)/100.0f),-0.467f);
 drawHud(hudv,0.20f,0.68f,0.92f,0.95f);
 if(r.hud.inVehicle){
  hudv.clear();addRect(hudv,0.665f,0.705f,0.965f,0.732f);addRect(hudv,0.670f,0.710f,0.960f,0.727f);
  addRect(hudv,0.670f,0.710f,0.670f+0.290f*(std::clamp(r.hud.vehicleHealth,0.0f,1000.0f)/1000.0f),0.727f);
  drawHud(hudv,0.92f,0.72f,0.16f,0.96f);
 }
 // Five wanted stars; active stars are gold, inactive stars stay dim.
 for(int k=0;k<5;++k){
  hudv.clear();const float sx=0.695f+k*.050f,sy=0.725f;
  for(int q=0;q<10;++q){
   const float a0=q*0.6283185f-1.5707963f,a1=(q+1)*0.6283185f-1.5707963f;
   const float rr0=(q%2==0?0.014f:0.0065f),rr1=((q+1)%2==0?0.014f:0.0065f);
   hudv.push_back({sx,sy,0,1,0,0});
   hudv.push_back({sx+std::cos(a0)*rr0,sy+std::sin(a0)*rr0,0,1,0,0});
   hudv.push_back({sx+std::cos(a1)*rr1,sy+std::sin(a1)*rr1,0,1,0,0});
  }
  const bool active=k<std::clamp(r.hud.wantedLevel,0,5);
  drawHud(hudv,active?1.0f:0.30f,active?0.82f:0.32f,active?0.18f:0.36f,0.96f);
 }
 // Original GTA SA fist icon is used for the unarmed weapon slot.
 const int weaponId=std::clamp(r.hud.weaponId,0,48);
 drawHudSprite(r.weaponTextures[weaponId]?r.weaponTextures[weaponId]:r.hudFistTexture,0.625f,0.815f,0.690f,0.925f);
 // Ammo counter under the weapon icon.
 hudv.clear();int ammo=std::max(0,r.hud.ammo);int ammoDigits=0,ammoTmp=ammo;do{++ammoDigits;ammoTmp/=10;}while(ammoTmp>0&&ammoDigits<4);
 float ax=0.683f;for(int k=0;k<ammoDigits;++k){int d=ammo%10;ammo/=10;ax-=0.018f;digit(hudv,d,ax,0.785f,0.014f,0.034f);}
 drawHud(hudv,1.0f,1.0f,1.0f,0.95f);
 // SA-MP-style live minimap: project the actual city roads and building footprints
 // around the player, rotating the map with the camera heading.
 const float mapCx=-0.815f,mapCy=-0.805f,mapRadius=0.142f,mapScale=mapRadius/58.0f;
 drawHudSprite(r.hudRadarTexture,mapCx-mapRadius-0.012f,mapCy-mapRadius-0.012f,
               mapCx+mapRadius+0.012f,mapCy+mapRadius+0.012f);
 hudv.clear();
 auto mapPoint=[&](float wx,float wz){
  const float dx=wx-r.player.position.x,dz=wz-r.player.position.z;
  const float mx=(dx*std::cos(r.cameraYaw)-dz*std::sin(r.cameraYaw))*mapScale;
  const float my=(dx*std::sin(r.cameraYaw)+dz*std::cos(r.cameraYaw))*mapScale;
  return std::pair<float,float>{mapCx+mx,mapCy+my};
 };
 std::vector<Vertex> mapRoads,mapBuildings;
 auto mapQuad=[&](std::vector<Vertex>&out,float x,float z,float sx,float sz){
  const float hx=sx*.5f,hz=sz*.5f;
  const float wx[4]={-hx,hx,hx,-hx},wz[4]={-hz,-hz,hz,hz};
  Vertex vv[6];const int order[6]={0,1,2,0,2,3};
  for(int q=0;q<6;++q){int k=order[q];auto p=mapPoint(x+wx[k],z+wz[k]);
   vv[q]={p.first,p.second,0,1,0,0};}
  out.insert(out.end(),vv,vv+6);
 };
 // Roads are light grey strips; buildings are muted blocks, both taken from CityLayout.
 for(const auto&e:r.city.elements()){
  if(e.type!=CityElementType::Road&&e.type!=CityElementType::BuildingLot)continue;
  const float dx=e.center.x-r.player.position.x,dz=e.center.z-r.player.position.z;
  if(dx*dx+dz*dz>58.0f*58.0f)continue;
  if(e.type==CityElementType::Road)mapQuad(mapRoads,e.center.x,e.center.z,e.size.x,e.size.z);
  else mapQuad(mapBuildings,e.center.x,e.center.z,e.size.x,e.size.z);
 }
 drawHud(mapBuildings,0.17f,0.21f,0.19f,0.96f);
 drawHud(mapRoads,0.68f,0.70f,0.72f,0.96f);
 // Player arrow stays at the centre and points in the camera direction.
 hudv.clear();
 const float arrowA=r.cameraYaw;
 const float ax0=mapCx+std::sin(arrowA)*0.018f,ay0=mapCy+std::cos(arrowA)*0.018f;
 const float bx0=mapCx+std::cos(arrowA)*0.010f-std::sin(arrowA)*0.010f;
 const float by0=mapCy-std::sin(arrowA)*0.010f-std::cos(arrowA)*0.010f;
 const float cx0=mapCx-std::cos(arrowA)*0.010f-std::sin(arrowA)*0.010f;
 const float cy0=mapCy+std::sin(arrowA)*0.010f-std::cos(arrowA)*0.010f;
 hudv.push_back({ax0,ay0,0,1,0,0});hudv.push_back({bx0,by0,0,1,0,0});hudv.push_back({cx0,cy0,0,1,0,0});
 drawHud(hudv,1.0f,1.0f,1.0f,1.0f);
 // Compass marker rotates with the camera.
 drawHudSprite(r.hudNorthTexture,mapCx-0.012f,mapCy+mapRadius+0.006f,
               mapCx+0.012f,mapCy+mapRadius+0.030f);
 // Semi-transparent touch joystick on the right, leaving the classic radar unobstructed.
 hudv.clear();float jx=0.73f,jy=-0.70f;
 for(int k=0;k<32;++k){float a0=k*6.28318f/32,a1=(k+1)*6.28318f/32;
  hudv.push_back({jx,jy,0,1,0,0});hudv.push_back({jx+std::cos(a0)*0.14f,jy+std::sin(a0)*0.14f,0,1,0,0});hudv.push_back({jx+std::cos(a1)*0.14f,jy+std::sin(a1)*0.14f,0,1,0,0});}
 drawHud(hudv,0.08f,0.10f,0.12f,0.48f);
 glEnable(GL_DEPTH_TEST);eglSwapBuffers(r.display,r.surface);
}
void shutdown(Renderer&r){
 if(r.display!=EGL_NO_DISPLAY){eglMakeCurrent(r.display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
  for(auto t:r.textures)if(t)glDeleteTextures(1,&t);if(r.skyTexture)glDeleteTextures(1,&r.skyTexture);if(r.hudRadarTexture)glDeleteTextures(1,&r.hudRadarTexture);if(r.hudFistTexture)glDeleteTextures(1,&r.hudFistTexture);if(r.hudNorthTexture)glDeleteTextures(1,&r.hudNorthTexture);if(r.worldVbo)glDeleteBuffers(1,&r.worldVbo);if(r.vbo)glDeleteBuffers(1,&r.vbo);if(r.vao)glDeleteVertexArrays(1,&r.vao);if(r.program)glDeleteProgram(r.program);
  if(r.context!=EGL_NO_CONTEXT)eglDestroyContext(r.display,r.context);if(r.surface!=EGL_NO_SURFACE)eglDestroySurface(r.display,r.surface);eglTerminate(r.display);}
 r.display=EGL_NO_DISPLAY;r.surface=EGL_NO_SURFACE;r.context=EGL_NO_CONTEXT;r.worldBuilt=false;r.worldVbo=0;
}
void command(android_app*app,int32_t cmd){auto*r=static_cast<Renderer*>(app->userData);
 if(cmd==APP_CMD_INIT_WINDOW&&app->window){if(!init(*r,app->window))LOGE("OpenGL ES initialization failed");}
 else if(cmd==APP_CMD_TERM_WINDOW)shutdown(*r);
}
int32_t input(android_app*app,AInputEvent*e){
 auto*r=static_cast<Renderer*>(app->userData);
 if(AInputEvent_getType(e)!=AINPUT_EVENT_TYPE_MOTION)return 0;
 int action=AMotionEvent_getAction(e),masked=action&AMOTION_EVENT_ACTION_MASK;
 int ai=(action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
 auto findIndex=[&](int id){for(size_t i=0;i<AMotionEvent_getPointerCount(e);++i)if(AMotionEvent_getPointerId(e,i)==id)return static_cast<int>(i);return -1;};
 if(masked==AMOTION_EVENT_ACTION_DOWN||masked==AMOTION_EVENT_ACTION_POINTER_DOWN){
  float x=AMotionEvent_getX(e,ai),y=AMotionEvent_getY(e,ai);int id=AMotionEvent_getPointerId(e,ai);
  if(x<r->width*0.42f&&y>r->height*0.48f&&r->joystickPointer<0){r->joystick=true;r->joystickPointer=id;r->joyOriginX=x;r->joyOriginY=y;}
  else if(r->cameraPointer<0){r->cameraDrag=true;r->cameraPointer=id;r->cameraLastX=x;r->cameraLastY=y;}
  if(x>r->width*0.84f&&y>r->height*0.68f)r->sprint=true;
  return 1;
 }
 if(masked==AMOTION_EVENT_ACTION_MOVE){
  int ji=findIndex(r->joystickPointer);
  if(ji>=0){float x=AMotionEvent_getX(e,ji),y=AMotionEvent_getY(e,ji);float dx=(x-r->joyOriginX)/(r->width*0.16f),dy=(y-r->joyOriginY)/(r->height*0.16f);float m=std::max(1.0f,std::sqrt(dx*dx+dy*dy));r->joyX=std::clamp(dx/m,-1.0f,1.0f);r->joyY=std::clamp(-dy/m,-1.0f,1.0f);}
  int ci=findIndex(r->cameraPointer);
  if(ci>=0){float x=AMotionEvent_getX(e,ci),y=AMotionEvent_getY(e,ci);r->cameraYaw-=(x-r->cameraLastX)*0.006f;r->cameraPitch=std::clamp(r->cameraPitch-(y-r->cameraLastY)*0.003f,-0.35f,0.75f);r->cameraLastX=x;r->cameraLastY=y;}
  return 1;
 }
 if(masked==AMOTION_EVENT_ACTION_POINTER_UP||masked==AMOTION_EVENT_ACTION_UP||masked==AMOTION_EVENT_ACTION_CANCEL){
  int id=AMotionEvent_getPointerId(e,ai);
  if(id==r->joystickPointer){r->joystickPointer=-1;r->joystick=false;r->joyX=0;r->joyY=0;}
  if(id==r->cameraPointer){r->cameraPointer=-1;r->cameraDrag=false;}
  if(masked==AMOTION_EVENT_ACTION_UP||masked==AMOTION_EVENT_ACTION_CANCEL){r->joystickPointer=-1;r->cameraPointer=-1;r->joystick=false;r->cameraDrag=false;r->sprint=false;r->joyX=0;r->joyY=0;}
  return 1;
 }
 return 1;
}
}
void android_main(android_app*app){app_dummy();Renderer r{};r.assets=app->activity->assetManager;app->userData=&r;app->onAppCmd=command;app->onInputEvent=input;
 while(true){int events=0;android_poll_source*source=nullptr;while(ALooper_pollOnce(r.display==EGL_NO_DISPLAY?-1:0,nullptr,&events,reinterpret_cast<void**>(&source))>=0){if(source)source->process(app,source);if(app->destroyRequested){shutdown(r);return;}}
  if(r.display!=EGL_NO_DISPLAY)render(r);
 }
}