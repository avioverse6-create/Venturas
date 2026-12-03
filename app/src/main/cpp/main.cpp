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
#include <cstring>
#include <map>
#include <cctype>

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
struct ModelPart { GLuint vbo=0,texture=0,skinVbo=0; GLsizei count=0; std::array<float,64*16> inverseBind{}; };
struct AnimationClip { std::string name; float duration=0; uint32_t frameCount=0; std::vector<float> matrices; };
struct StaticObjectPart { ModelPart model; V3 position{}; V3 offset{}; float yaw=0.0f, scale=1.0f; };
struct WorldInstance { float rows[12]{}; };
struct CarDrawPart { GLuint vbo=0; GLsizei count=0; V3 color{}; };
struct CachedWorldTexture { GLuint id=0; size_t references=0; };
struct WorldModel {
 std::vector<WorldInstance> instances;
 std::vector<ModelPart> parts;
 GLint visibleFirst=0;
 GLsizei visibleCount=0;
 bool loaded=false,attempted=false;
};
struct Renderer {
 EGLDisplay display=EGL_NO_DISPLAY; EGLSurface surface=EGL_NO_SURFACE; EGLContext context=EGL_NO_CONTEXT;
 AAssetManager* assets=nullptr; int width=0,height=0;
 GLuint program=0,vao=0,vbo=0,worldVbo=0,groundVbo=0,boneUbo=0,instanceVbo=0,skyTexture=0,hudRadarTexture=0,hudFistTexture=0,hudNorthTexture=0; std::vector<ModelPart> cjParts; std::vector<StaticObjectPart> mapObjectParts; std::array<CarDrawPart,5> carParts{}; bool carReady=false,carMode=true,carToggleLatch=false; float carSpeed=0.0f; std::map<int,WorldModel> vcsModels; std::map<std::string,CachedWorldTexture> worldTextureCache; std::vector<AnimationClip> cjAnimations; bool cjModelLoaded=false,cjSkinDataLoaded=false,cjAnimationsLoaded=false; uint32_t cjAnimationFps=30; double animationClock=0.0; PlayerAnimation lastCJAnimation=PlayerAnimation::IdleLook; std::array<GLuint,49> weaponTextures{}; std::array<GLint,kSampTextureCatalog.size()> worldFirst{}; std::array<GLsizei,kSampTextureCatalog.size()> worldCount{}; bool worldBuilt=false; GLint modelScaleLoc=-1,modelOffsetLoc=-1,useInstancingLoc=-1; float cjModelScale=1.0f,cjOffsetX=0.0f,cjOffsetY=0.0f,cjOffsetZ=0.0f; GLint texLoc=-1,useTexLoc=-1,colorLoc=-1,useSkyLoc=-1,skyRightLoc=-1,skyUpLoc=-1,skyForwardLoc=-1,skyAspectLoc=-1,screenSpaceLoc=-1,cameraPosLoc=-1,cameraRightLoc=-1,cameraUpLoc=-1,cameraForwardLoc=-1,viewAspectLoc=-1,hudClipLoc=-1,hudClipCenterLoc=-1,hudClipRadiusLoc=-1,hudClipAspectLoc=-1,modelTransformLoc=-1,modelPositionLoc=-1,modelYawLoc=-1;
 std::array<GLuint,kSampTextureCatalog.size()> textures{};
 std::array<bool,kSampTextureCatalog.size()> textureReady{};
 CityLayout city; PlayerController controller; PlayerState player; HudModel hud; ANativeActivity* activity=nullptr; double footstepTimer=0.0;
 V3 cameraFollow{}; bool cameraFollowReady=false; bool joystick=false,cameraDrag=false,sprint=false,attack=false,jump=false; float sprintEnergy=100.0f; int joystickPointer=-1,cameraPointer=-1,attackPointer=-1,sprintPointer=-1,jumpPointer=-1; float joyX=0,joyY=0,joyOriginX=0,joyOriginY=0,cameraLastX=0,cameraLastY=0,cameraYaw=0.0f,cameraPitch=0.16f,cameraYawTarget=0.0f,cameraPitchTarget=0.16f; double lastTime=0,previousFrameTime=0;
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
bool readAsset(AAssetManager* manager,const char* path,std::vector<unsigned char>& out){
 AAsset*a=AAssetManager_open(manager,path,AASSET_MODE_BUFFER);if(!a)return false;
 const off_t len=AAsset_getLength(a);if(len<=0){AAsset_close(a);return false;}
 out.resize(static_cast<size_t>(len));const int got=AAsset_read(a,out.data(),out.size());AAsset_close(a);
 return got==static_cast<int>(out.size());
}
bool loadCJTransform(Renderer&r){
 std::vector<unsigned char> data;
 if(!readAsset(r.assets,"cj/model_transform.bin",data)||data.size()!=4u*sizeof(float)){LOGE("Missing/invalid CJ post-skin normalization transform");return false;}
 float v[4]{};std::memcpy(v,data.data(),sizeof(v));
 if(!std::isfinite(v[0])||v[0]<=0.0f||v[0]>1000000.0f||!std::isfinite(v[1])||!std::isfinite(v[2])||!std::isfinite(v[3]))return false;
 r.cjModelScale=v[0];r.cjOffsetX=-v[1]*v[0];r.cjOffsetY=-v[2]*v[0];r.cjOffsetZ=-v[3]*v[0];
 LOGE("Loaded post-skin CJ normalization scale %.6f",r.cjModelScale);return true;
}
bool loadCJAnimations(Renderer&r){
 std::vector<unsigned char> data;if(!readAsset(r.assets,"animations/ped.bin",data)||data.size()<12){LOGE("Missing baked GTA SA pedestrian animation data");return false;}
 const unsigned char*p=data.data();if(std::memcmp(p,"VAN1",4)!=0)return false;p+=4;
 auto u32=[&](){uint32_t v;std::memcpy(&v,p,4);p+=4;return v;};
 auto f32=[&](){float v;std::memcpy(&v,p,4);p+=4;return v;};
 const uint32_t fps=u32(),clipCount=u32();if(fps==0||fps>120||clipCount!=3)return false;
 r.cjAnimationFps=fps;
 constexpr size_t frameBytes=64u*16u*sizeof(float);
 for(uint32_t ci=0;ci<clipCount;++ci){
  if(static_cast<size_t>(data.data()+data.size()-p)<40)return false;
  char name[33]{};std::memcpy(name,p,32);p+=32;AnimationClip clip;clip.name=name;clip.duration=f32();clip.frameCount=u32();
  if(!std::isfinite(clip.duration)||clip.duration<=0||clip.frameCount<2||clip.frameCount>10000)return false;
  const size_t bytes=static_cast<size_t>(clip.frameCount)*frameBytes;
  if(bytes>static_cast<size_t>(data.data()+data.size()-p))return false;
  // bake_animations.py serializes matrices as row-major 4x4 arrays.
  // The GLES skinning path and inverseBind palette use column-major arrays.
  // Transpose each matrix while loading so both operands share one convention.
  std::vector<float> rowMajor(static_cast<size_t>(clip.frameCount)*64u*16u);
  std::memcpy(rowMajor.data(),p,bytes);p+=bytes;
  clip.matrices.resize(rowMajor.size());
  for(uint32_t frameIndex=0;frameIndex<clip.frameCount;++frameIndex){
   for(uint32_t bone=0;bone<64;++bone){
    const size_t base=(static_cast<size_t>(frameIndex)*64u+bone)*16u;
    for(int row=0;row<4;++row)for(int col=0;col<4;++col)
     clip.matrices[base+static_cast<size_t>(col*4+row)]=rowMajor[base+static_cast<size_t>(row*4+col)];
   }
  }
  if(!std::all_of(clip.matrices.begin(),clip.matrices.end(),[](float v){return std::isfinite(v);})){LOGE("Non-finite matrix in GTA clip %s",name);return false;}
  r.cjAnimations.push_back(std::move(clip));
 }
 if(p!=data.data()+data.size()){LOGE("Unexpected trailing bytes in baked GTA animation bundle");return false;}
 auto hasClip=[&](const char* wanted){for(const auto& clip:r.cjAnimations){if(clip.name.size()!=std::strlen(wanted))continue;bool same=true;for(size_t i=0;i<clip.name.size();++i)if(std::toupper(static_cast<unsigned char>(clip.name[i]))!=std::toupper(static_cast<unsigned char>(wanted[i]))){same=false;break;}if(same)return true;}return false;};
 r.cjAnimationsLoaded=hasClip("IDLE_VENTURAS")&&hasClip("WALK_VENTURAS")&&hasClip("RUN_VENTURAS");
 if(!r.cjAnimationsLoaded){r.cjAnimations.clear();LOGE("Procedural Venturas animation bundle is incomplete");return false;}
 LOGE("Loaded original Venturas procedural clips (%u FPS)",fps);return true;
}
void multiplyColumnMajor(const float*a,const float*b,float*out){
 for(int col=0;col<4;++col)for(int row=0;row<4;++row){float v=0;for(int k=0;k<4;++k)v+=a[k*4+row]*b[col*4+k];out[col*4+row]=v;}
}
void gtaSkinToRuntimeBasis(const float*source,float*out){
 // C maps GTA Z-up coordinates (x,y,z) to runtime Y-up (x,z,-y).
 // Matrices are column-major: runtime skin = C * GTA skin * inverse(C).
 out[0]= source[0]; out[4]= source[8];  out[8]=-source[4];  out[12]= source[12];
 out[1]= source[2]; out[5]= source[10]; out[9]=-source[6];  out[13]= source[14];
 out[2]=-source[1]; out[6]=-source[9];  out[10]=source[5];  out[14]=-source[13];
 out[3]=0.0f; out[7]=0.0f; out[11]=0.0f; out[15]=1.0f;
}
const AnimationClip* chooseCJClip(const Renderer&r){
 const char* wanted=r.player.animation==PlayerAnimation::Run?"RUN_VENTURAS":(r.player.animation==PlayerAnimation::Walk?"WALK_VENTURAS":"IDLE_VENTURAS");
 for(const auto&clip:r.cjAnimations){
  if(clip.name.size()!=std::strlen(wanted))continue;bool same=true;
  for(size_t i=0;i<clip.name.size();++i)if(std::toupper(static_cast<unsigned char>(clip.name[i]))!=std::toupper(static_cast<unsigned char>(wanted[i]))){same=false;break;}
  if(same)return &clip;
 }
 return nullptr;
}
bool uploadCJPalette(Renderer&r,const ModelPart&part,const AnimationClip*clip){
 std::array<float,64*16> palette{};
 for(int i=0;i<64;++i)palette[i*16]=palette[i*16+5]=palette[i*16+10]=palette[i*16+15]=1.0f;
 bool valid=clip&&clip->frameCount>=2&&clip->matrices.size()==static_cast<size_t>(clip->frameCount)*64u*16u&&std::isfinite(clip->duration)&&clip->duration>0.0f&&r.cjAnimationFps>0;
 if(valid){
  const float t=std::fmod(static_cast<float>(r.animationClock),clip->duration);
  const float frame=std::max(0.0f,t*static_cast<float>(r.cjAnimationFps));
  const uint32_t a=std::min(static_cast<uint32_t>(frame),clip->frameCount-1);
  const uint32_t b=std::min(a+1,clip->frameCount-1);
  const float blend=(a==clip->frameCount-1)?0.0f:frame-std::floor(frame);
  const size_t baseA=static_cast<size_t>(a)*64u*16u,baseB=static_cast<size_t>(b)*64u*16u;
  for(int bone=0;bone<64&&valid;++bone){
   float global[16],inverse[16],skin[16],runtimeSkin[16];
   for(int k=0;k<16;++k){const size_t index=static_cast<size_t>(bone)*16u+k;global[k]=clip->matrices[baseA+index]+(clip->matrices[baseB+index]-clip->matrices[baseA+index])*blend;inverse[k]=part.inverseBind[index];}
   multiplyColumnMajor(global,inverse,skin);
   std::copy(skin,skin+16,runtimeSkin);
   for(float value:runtimeSkin)if(!std::isfinite(value)||std::fabs(value)>10000.0f){valid=false;break;}
   if(valid)std::copy(runtimeSkin,runtimeSkin+16,palette.begin()+bone*16);
  }
 }
 if(!valid){for(int i=0;i<64;++i){float*m=palette.data()+i*16;std::fill(m,m+16,0.0f);m[0]=m[5]=m[10]=m[15]=1.0f;}}
 glBindBuffer(GL_UNIFORM_BUFFER,r.boneUbo);glBufferSubData(GL_UNIFORM_BUFFER,0,sizeof(palette),palette.data());glBindBufferBase(GL_UNIFORM_BUFFER,0,r.boneUbo);
 return valid;
}
bool loadCJParts(Renderer&r){
 bool complete=true;
 for(int i=0;i<32;++i){
  char path[64];std::snprintf(path,sizeof(path),"cj/part_%d.bin",i);
  AAsset*a=AAssetManager_open(r.assets,path,AASSET_MODE_BUFFER);if(!a){if(i==0)complete=false;break;}
  const off_t len=AAsset_getLength(a);uint32_t count=0;
  if(len<4||AAsset_read(a,&count,4)!=4||count==0||static_cast<uint64_t>(count)*sizeof(Vertex)+4>static_cast<uint64_t>(len)){AAsset_close(a);complete=false;break;}
  std::vector<Vertex> vertices(count);int bytes=AAsset_read(a,vertices.data(),vertices.size()*sizeof(Vertex));AAsset_close(a);
  if(bytes!=static_cast<int>(vertices.size()*sizeof(Vertex))){complete=false;break;}
  ModelPart part{};part.count=static_cast<GLsizei>(count);glGenBuffers(1,&part.vbo);glBindBuffer(GL_ARRAY_BUFFER,part.vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
  char tp[64];std::snprintf(tp,sizeof(tp),"cj/part_%d.png",i);AAsset*ta=AAssetManager_open(r.assets,tp,AASSET_MODE_BUFFER);
  if(ta){off_t tl=AAsset_getLength(ta);std::vector<unsigned char>tb(static_cast<size_t>(tl));int tg=AAsset_read(ta,tb.data(),tb.size());AAsset_close(ta);int w=0,h=0,n=0;unsigned char*p=tg>0?stbi_load_from_memory(tb.data(),tg,&w,&h,&n,4):nullptr;
   if(p){glGenTextures(1,&part.texture);glBindTexture(GL_TEXTURE_2D,part.texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(p);}
  }
  char bp[72];std::snprintf(bp,sizeof(bp),"cj/part_%d.bind.bin",i);
  std::vector<unsigned char> bindBytes;if(!readAsset(r.assets,bp,bindBytes)||bindBytes.size()!=64u*16u*sizeof(float)){if(part.texture)glDeleteTextures(1,&part.texture);glDeleteBuffers(1,&part.vbo);complete=false;LOGE("Missing/invalid CJ inverse bind matrices: %s",bp);break;}
  for(int bone=0;bone<64;++bone)for(int row=0;row<4;++row)for(int col=0;col<4;++col){
   float value=0.0f;const size_t offset=(static_cast<size_t>(bone)*16u+static_cast<size_t>(row*4+col))*sizeof(float);
   std::memcpy(&value,bindBytes.data()+offset,sizeof(float));if(!std::isfinite(value)){complete=false;break;}
   part.inverseBind[bone*16+col*4+row]=value;
  }
  if(!complete){if(part.texture)glDeleteTextures(1,&part.texture);glDeleteBuffers(1,&part.vbo);break;}
  char sp[72];std::snprintf(sp,sizeof(sp),"cj/part_%d.skin.bin",i);
  AAsset*sa=AAssetManager_open(r.assets,sp,AASSET_MODE_BUFFER);
  if(!sa){if(part.texture)glDeleteTextures(1,&part.texture);glDeleteBuffers(1,&part.vbo);LOGE("Missing CJ skin weights: %s",sp);complete=false;break;}
  const off_t slen=AAsset_getLength(sa);uint32_t skinCount=0;
  if(slen<4||AAsset_read(sa,&skinCount,4)!=4||skinCount!=count||static_cast<uint64_t>(slen)!=4ull+static_cast<uint64_t>(count)*20ull){AAsset_close(sa);if(part.texture)glDeleteTextures(1,&part.texture);glDeleteBuffers(1,&part.vbo);LOGE("Invalid CJ skin stream: %s",sp);complete=false;break;}
  std::vector<unsigned char> skin(static_cast<size_t>(slen-4));
  const int skinBytes=AAsset_read(sa,skin.data(),skin.size());AAsset_close(sa);
  if(skinBytes!=static_cast<int>(skin.size())){if(part.texture)glDeleteTextures(1,&part.texture);glDeleteBuffers(1,&part.vbo);complete=false;break;}
  glGenBuffers(1,&part.skinVbo);glBindBuffer(GL_ARRAY_BUFFER,part.skinVbo);glBufferData(GL_ARRAY_BUFFER,skin.size(),skin.data(),GL_STATIC_DRAW);
  r.cjParts.push_back(part);LOGE("Loaded CJ RenderWare mesh part %d (%u triangles) with four-bone skin weights",i,count/3);
 }
 if(!complete){for(auto&p:r.cjParts){if(p.texture)glDeleteTextures(1,&p.texture);if(p.vbo)glDeleteBuffers(1,&p.vbo);if(p.skinVbo)glDeleteBuffers(1,&p.skinVbo);}r.cjParts.clear();}r.cjSkinDataLoaded=complete&&!r.cjParts.empty();r.cjModelLoaded=r.cjSkinDataLoaded;return r.cjModelLoaded;
}
bool loadStaticObject(Renderer&r,const char*directory,V3 position,float yaw){
 std::vector<unsigned char> transform;
 char transformPath[128];std::snprintf(transformPath,sizeof(transformPath),"%s/transform.bin",directory);
 if(!readAsset(r.assets,transformPath,transform)||transform.size()!=16){LOGE("Missing static object transform: %s",transformPath);return false;}
 float t[4]{};std::memcpy(t,transform.data(),16);
 if(!std::all_of(t,t+4,[](float v){return std::isfinite(v);})||t[0]<=0.0f)return false;
 int loaded=0;
 for(int i=0;i<64;++i){
  char path[128];std::snprintf(path,sizeof(path),"%s/part_%d.bin",directory,i);
  std::vector<unsigned char> data;if(!readAsset(r.assets,path,data)){if(i==0){LOGE("Missing static object mesh: %s",path);return false;}break;}
  if(data.size()<4)return false;uint32_t count=0;std::memcpy(&count,data.data(),4);
  if(!count||count%3||data.size()!=4ull+static_cast<uint64_t>(count)*sizeof(Vertex))return false;
  ModelPart model{};model.count=static_cast<GLsizei>(count);glGenBuffers(1,&model.vbo);glBindBuffer(GL_ARRAY_BUFFER,model.vbo);
  glBufferData(GL_ARRAY_BUFFER,data.size()-4,data.data()+4,GL_STATIC_DRAW);
  char texturePath[128];std::snprintf(texturePath,sizeof(texturePath),"%s/part_%d.png",directory,i);
  std::vector<unsigned char> pngBytes;
  if(readAsset(r.assets,texturePath,pngBytes)){
   int w=0,h=0,n=0;unsigned char*p=stbi_load_from_memory(pngBytes.data(),static_cast<int>(pngBytes.size()),&w,&h,&n,4);
   if(p){glGenTextures(1,&model.texture);glBindTexture(GL_TEXTURE_2D,model.texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(p);}
  }
  StaticObjectPart part{};part.model=model;part.position=position;part.yaw=yaw;part.scale=t[0];part.offset={-t[1]*t[0],-t[2]*t[0],-t[3]*t[0]};r.mapObjectParts.push_back(part);++loaded;
 }
 LOGE("Loaded original SA object %s: %d mesh parts",directory,loaded);return loaded>0;
}
void releaseWorldTexture(Renderer&r,GLuint texture){
 if(!texture)return;
 for(auto it=r.worldTextureCache.begin();it!=r.worldTextureCache.end();++it){
  if(it->second.id!=texture)continue;
  if(it->second.references>0)--it->second.references;
  if(it->second.references==0){glDeleteTextures(1,&it->second.id);r.worldTextureCache.erase(it);}
  return;
 }
}
bool loadWorldModel(Renderer&r,int modelId,WorldModel&world){
 auto fail=[&](){for(auto&item:world.parts){if(item.vbo)glDeleteBuffers(1,&item.vbo);releaseWorldTexture(r,item.texture);}world.parts.clear();world.loaded=false;return false;};
 char manifestPath[96];std::snprintf(manifestPath,sizeof(manifestPath),"world/models/%d/manifest.bin",modelId);
 std::vector<unsigned char> manifest;if(!readAsset(r.assets,manifestPath,manifest)||manifest.size()<4)return fail();
 uint32_t partCount=0;std::memcpy(&partCount,manifest.data(),4);
 if(partCount==0||partCount>256||manifest.size()!=4ull+static_cast<uint64_t>(partCount)*20ull)return fail();
 for(uint32_t i=0;i<partCount;++i){
  const size_t entry=4+static_cast<size_t>(i)*20;uint32_t expectedCount=0;
  std::memcpy(&expectedCount,manifest.data()+entry,4);
  char textureKey[17]{};std::memcpy(textureKey,manifest.data()+entry+4,16);
  char meshPath[128];std::snprintf(meshPath,sizeof(meshPath),"world/models/%d/part_%u.bin",modelId,i);
  std::vector<unsigned char> data;if(!readAsset(r.assets,meshPath,data)||data.size()<4)return fail();
  uint32_t count=0;std::memcpy(&count,data.data(),4);
  if(count!=expectedCount||count==0||count%3||data.size()!=4ull+static_cast<uint64_t>(count)*sizeof(Vertex))return fail();
  ModelPart part{};part.count=static_cast<GLsizei>(count);glGenBuffers(1,&part.vbo);
  glBindBuffer(GL_ARRAY_BUFFER,part.vbo);glBufferData(GL_ARRAY_BUFFER,data.size()-4,data.data()+4,GL_STATIC_DRAW);
  if(textureKey[0]){
   std::string key(textureKey);auto found=r.worldTextureCache.find(key);
   if(found!=r.worldTextureCache.end()){part.texture=found->second.id;++found->second.references;}
   else{
    char texturePath[96];std::snprintf(texturePath,sizeof(texturePath),"world/textures/%s.png",key.c_str());
    std::vector<unsigned char> pngBytes;
    if(readAsset(r.assets,texturePath,pngBytes)){
     int w=0,h=0,n=0;unsigned char*pixels=stbi_load_from_memory(pngBytes.data(),static_cast<int>(pngBytes.size()),&w,&h,&n,4);
     if(pixels&&w>0&&h>0){
      glGenTextures(1,&part.texture);glBindTexture(GL_TEXTURE_2D,part.texture);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
      glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
      glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(pixels);
      r.worldTextureCache.emplace(key,CachedWorldTexture{part.texture,1});
     }else if(pixels)stbi_image_free(pixels);
    }
   }
  }
  world.parts.push_back(part);
 }
 world.loaded=!world.parts.empty();return world.loaded;
}
void unloadWorldModel(Renderer&r,WorldModel&world){
 for(auto&part:world.parts){if(part.vbo)glDeleteBuffers(1,&part.vbo);releaseWorldTexture(r,part.texture);}
 world.parts.clear();world.loaded=false;world.attempted=false;
}
bool loadVcs2ompWorld(Renderer&r){
 AAssetDir*dir=AAssetManager_openDir(r.assets,"world/instances");
 if(!dir){LOGE("VCS2OMP instance directory missing");return false;}
 size_t instanceTotal=0;
 while(const char*entry=AAssetDir_getNextFileName(dir)){
  std::string name(entry);if(name.size()<5||name.substr(name.size()-4)!=".bin")continue;
  const std::string stem=name.substr(0,name.size()-4);int modelId=0;
  try{size_t used=0;modelId=std::stoi(stem,&used);if(used!=stem.size())continue;}catch(...){continue;}
  char path[96];std::snprintf(path,sizeof(path),"world/instances/%s",name.c_str());
  std::vector<unsigned char>data;if(!readAsset(r.assets,path,data)||data.size()<4)continue;
  uint32_t count=0;std::memcpy(&count,data.data(),4);
  if(count==0||data.size()!=4ull+static_cast<uint64_t>(count)*12ull*sizeof(float)){
   LOGE("Invalid VCS2OMP instance stream: %s",path);continue;
  }
  WorldModel world;world.instances.resize(count);
  std::memcpy(world.instances.data(),data.data()+4,static_cast<size_t>(count)*sizeof(WorldInstance));
  instanceTotal+=count;r.vcsModels.emplace(modelId,std::move(world));
 }
 AAssetDir_close(dir);
 if(r.vcsModels.empty()){LOGE("No VCS2OMP instance streams found");return false;}
 std::vector<unsigned char>collisionData;
 if(readAsset(r.assets,"world/collisions.bin",collisionData)&&collisionData.size()>=4){
  uint32_t count=0;std::memcpy(&count,collisionData.data(),4);
  if(count<=100000&&collisionData.size()==4ull+static_cast<uint64_t>(count)*6ull*sizeof(float)){
   for(uint32_t i=0;i<count;++i){
    float box[6]{};std::memcpy(box,collisionData.data()+4+static_cast<size_t>(i)*sizeof(box),sizeof(box));
    if(!std::all_of(box,box+6,[](float v){return std::isfinite(v);}))continue;
    r.city.addCollisionObstacle({{box[0],box[1],box[2]},{box[3],box[4],box[5]}});
   }
   LOGE("Loaded %u VCS2OMP collision bounds",count);
  }else LOGE("Invalid VCS2OMP collision stream");
 }else LOGE("VCS2OMP collision stream missing");
 std::vector<unsigned char> groundData;
 if(readAsset(r.assets,"world/ground.bin",groundData)&&groundData.size()>=4){
  uint32_t count=0;std::memcpy(&count,groundData.data(),4);
  if(count<=100000&&groundData.size()==4ull+static_cast<uint64_t>(count)*6ull*sizeof(float)){
   for(uint32_t i=0;i<count;++i){
    float box[6]{};std::memcpy(box,groundData.data()+4+static_cast<size_t>(i)*sizeof(box),sizeof(box));
    if(std::all_of(box,box+6,[](float v){return std::isfinite(v);}))
     r.city.addGroundSurface({{box[0],box[1],box[2]},{box[3],box[4],box[5]}});
   }
   LOGE("Loaded %u road/bridge support surfaces",count);
  }else LOGE("Invalid road support stream");
 }else LOGE("VCS2OMP road support stream missing");
 glGenBuffers(1,&r.instanceVbo);
 LOGE("Indexed VCS2OMP world: %zu model IDs, %zu placements",r.vcsModels.size(),instanceTotal);
 return true;
}
bool init(Renderer&r,ANativeWindow*window){
 r.display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(r.display==EGL_NO_DISPLAY||!eglInitialize(r.display,nullptr,nullptr))return false;
 const EGLint attrs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
 EGLConfig cfg{};EGLint count=0;eglChooseConfig(r.display,attrs,&cfg,1,&count);if(!count)return false;
 const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};r.context=eglCreateContext(r.display,cfg,EGL_NO_CONTEXT,ca);
 r.surface=eglCreateWindowSurface(r.display,cfg,window,nullptr);
 if(r.context==EGL_NO_CONTEXT||r.surface==EGL_NO_SURFACE||!eglMakeCurrent(r.display,r.surface,r.surface,r.context))return false;
 eglQuerySurface(r.display,r.surface,EGL_WIDTH,&r.width);eglQuerySurface(r.display,r.surface,EGL_HEIGHT,&r.height);
 const char* vs="#version 300 es\nlayout(location=0)in vec4 p;layout(location=1)in vec2 uvIn;layout(location=2)in vec4 boneIds;layout(location=3)in vec4 boneWeights;layout(location=4)in vec4 instanceRow0;layout(location=5)in vec4 instanceRow1;layout(location=6)in vec4 instanceRow2;layout(std140)uniform BoneBlock{mat4 boneMatrices[64];};uniform int useSkinning;uniform int useInstancing;uniform int screenSpace;uniform int useModelTransform;uniform vec3 modelPosition;uniform float modelYaw;uniform float modelScale;uniform vec3 modelOffset;uniform vec3 cameraPosition;uniform vec3 cameraRight;uniform vec3 cameraUp;uniform vec3 cameraForward;uniform float viewAspect;out vec2 uv;out vec2 screenPos;void main(){screenPos=p.xy;if(screenSpace==1){gl_Position=p;}else{vec4 local=p;if(useSkinning==1){mat4 skin=boneMatrices[int(clamp(boneIds.x,0.0,63.0))]*boneWeights.x+boneMatrices[int(clamp(boneIds.y,0.0,63.0))]*boneWeights.y+boneMatrices[int(clamp(boneIds.z,0.0,63.0))]*boneWeights.z+boneMatrices[int(clamp(boneIds.w,0.0,63.0))]*boneWeights.w;local=skin*p;}vec3 world=local.xyz;if(useInstancing==1){vec4 q=vec4(local.xyz,1.0);world=vec3(dot(instanceRow0,q),dot(instanceRow1,q),dot(instanceRow2,q));}else if(useModelTransform==1){vec3 transformed=local.xyz*modelScale+modelOffset;float c=cos(modelYaw),s=sin(modelYaw);world=vec3(modelPosition.x+c*transformed.x+s*transformed.z,modelPosition.y+transformed.y,modelPosition.z-s*transformed.x+c*transformed.z);}vec3 d=world-cameraPosition;float z=dot(d,cameraForward);float x=dot(d,cameraRight)/(0.7002*viewAspect);float y=dot(d,cameraUp)/0.7002;float clipZ=((180.0+0.15)/(180.0-0.15))*z-(2.0*180.0*0.15/(180.0-0.15));gl_Position=vec4(x,y,clipZ,z);}uv=uvIn;}";
 const char* fs="#version 300 es\nprecision highp float;in vec2 uv;uniform sampler2D tex;uniform int useTex;uniform int useSky;uniform vec4 tint;uniform vec3 skyRight;uniform vec3 skyUp;uniform vec3 skyForward;uniform float skyAspect;uniform int hudClipCircle;uniform vec2 hudClipCenter;uniform float hudClipRadius;uniform float hudClipAspect;in vec2 screenPos;out vec4 outColor;void main(){if(hudClipCircle==1&&length(vec2((screenPos.x-hudClipCenter.x)*hudClipAspect,screenPos.y-hudClipCenter.y))>hudClipRadius)discard;if(useSky==1){vec2 ndc=uv*2.0-1.0;vec3 d=normalize(skyForward+skyRight*ndc.x*0.7002*skyAspect+skyUp*ndc.y*0.7002);float lon=atan(d.x,d.z);float lat=asin(clamp(d.y,-1.0,1.0));float skyV=clamp(0.5-lat/3.14159265,0.035,0.965);vec2 suv=vec2(lon/6.28318530718+0.5,skyV);outColor=texture(tex,suv);}else{outColor=useTex==1?texture(tex,uv)*tint:tint;}}";
 GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);r.program=glCreateProgram();glAttachShader(r.program,v);glAttachShader(r.program,f);glLinkProgram(r.program);glDeleteShader(v);glDeleteShader(f);
 GLint linked=0;glGetProgramiv(r.program,GL_LINK_STATUS,&linked);if(!linked){LOGE("program link failed");return false;}
 glUseProgram(r.program);GLint skinLoc=glGetUniformLocation(r.program,"useSkinning");glUniform1i(skinLoc,0);std::array<float,64*16> identityBones{};for(int b=0;b<64;++b){identityBones[b*16+0]=1.0f;identityBones[b*16+5]=1.0f;identityBones[b*16+10]=1.0f;identityBones[b*16+15]=1.0f;}glGenBuffers(1,&r.boneUbo);glBindBuffer(GL_UNIFORM_BUFFER,r.boneUbo);glBufferData(GL_UNIFORM_BUFFER,sizeof(identityBones),identityBones.data(),GL_DYNAMIC_DRAW);GLuint boneBlock=glGetUniformBlockIndex(r.program,"BoneBlock");if(boneBlock!=GL_INVALID_INDEX){glUniformBlockBinding(r.program,boneBlock,0);glBindBufferBase(GL_UNIFORM_BUFFER,0,r.boneUbo);}r.modelTransformLoc=glGetUniformLocation(r.program,"useModelTransform");r.useInstancingLoc=glGetUniformLocation(r.program,"useInstancing");r.modelPositionLoc=glGetUniformLocation(r.program,"modelPosition");r.modelYawLoc=glGetUniformLocation(r.program,"modelYaw");r.modelScaleLoc=glGetUniformLocation(r.program,"modelScale");r.modelOffsetLoc=glGetUniformLocation(r.program,"modelOffset");r.texLoc=glGetUniformLocation(r.program,"tex");r.useTexLoc=glGetUniformLocation(r.program,"useTex");r.colorLoc=glGetUniformLocation(r.program,"tint");r.useSkyLoc=glGetUniformLocation(r.program,"useSky");r.skyRightLoc=glGetUniformLocation(r.program,"skyRight");r.skyUpLoc=glGetUniformLocation(r.program,"skyUp");r.skyForwardLoc=glGetUniformLocation(r.program,"skyForward");r.skyAspectLoc=glGetUniformLocation(r.program,"skyAspect");r.screenSpaceLoc=glGetUniformLocation(r.program,"screenSpace");r.cameraPosLoc=glGetUniformLocation(r.program,"cameraPosition");r.cameraRightLoc=glGetUniformLocation(r.program,"cameraRight");r.cameraUpLoc=glGetUniformLocation(r.program,"cameraUp");r.cameraForwardLoc=glGetUniformLocation(r.program,"cameraForward");r.viewAspectLoc=glGetUniformLocation(r.program,"viewAspect");r.hudClipLoc=glGetUniformLocation(r.program,"hudClipCircle");r.hudClipCenterLoc=glGetUniformLocation(r.program,"hudClipCenter");r.hudClipRadiusLoc=glGetUniformLocation(r.program,"hudClipRadius");r.hudClipAspectLoc=glGetUniformLocation(r.program,"hudClipAspect");
 glGenVertexArrays(1,&r.vao);glBindVertexArray(r.vao);glGenBuffers(1,&r.vbo);glBindBuffer(GL_ARRAY_BUFFER,r.vbo);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(4*sizeof(float)));glEnableVertexAttribArray(2);glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,20,nullptr);glEnableVertexAttribArray(3);glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,20,reinterpret_cast<void*>(4*sizeof(float)));
 glEnable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 r.city.generateMediumDistrict();
 // No fallback terrain is rendered: retain only the invisible spawn collision support.
 // Legacy SA world textures, blockout props and animation clips are not loaded.
 loadSkyTexture(r);loadVcs2ompWorld(r);loadCJParts(r);if(r.cjModelLoaded&&!loadCJTransform(r)){r.cjModelLoaded=false;LOGE("Character rendering disabled: normalization metadata is invalid");}if(r.cjModelLoaded)loadCJAnimations(r);loadHudSprite(r,"hud/radardisc.png",r.hudRadarTexture);loadHudSprite(r,"hud/fist.png",r.hudFistTexture);loadHudSprite(r,"hud/radar_north.png",r.hudNorthTexture);
 for(int id=0;id<=18;++id){char path[64];std::snprintf(path,sizeof(path),"hud/weapons/%d.png",id);loadHudSprite(r,path,r.weaponTextures[id]);}
 for(int id=22;id<=48;++id){char path[64];std::snprintf(path,sizeof(path),"hud/weapons/%d.png",id);loadHudSprite(r,path,r.weaponTextures[id]);}
 LOGE("Legacy world textures skipped; VCS2OMP world instance streams indexed.");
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
  const float edge=std::max(std::fabs(along)/(length*.5f),std::fabs(across)/(depth*.5f));
  const float envelope=std::pow(std::max(0.0f,1.0f-edge),1.45f);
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
  const float y=-.12f+std::max(0.0f,envelope*(ridge+crags+terraces));
  return V3{cx+along,y,cz+across};
 };
 for(int z=0;z<nz;++z)for(int x=0;x<nx;++x){
  const V3 a=point(x,z),b=point(x+1,z),c=point(x+1,z+1),d=point(x,z+1);
  auto put=[&](V3 p){o.push_back({p.x,p.y,p.z,1,p.x/19.0f,p.z/19.0f});};
  put(a);put(b);put(c);put(a);put(c);put(d);
 }
 // Close every cut edge with a deep skirt so the range is embedded in the terrain.
 auto skirt=[&](V3 a,V3 b){
  V3 lowA{a.x,-9.0f,a.z},lowB{b.x,-9.0f,b.z};
  auto put=[&](V3 p){o.push_back({p.x,p.y,p.z,1,p.x/19.0f,p.z/19.0f});};
  put(a);put(b);put(lowB);put(a);put(lowB);put(lowA);
 };
 for(int x=0;x<nx;++x){skirt(point(x,0),point(x+1,0));skirt(point(x+1,nz),point(x,nz));}
 for(int z=0;z<nz;++z){skirt(point(0,z+1),point(0,z));skirt(point(nx,z),point(nx,z+1));}
}

void ellipsoid(std::vector<Vertex>&o,V3 c,float rx,float ry,float rz,int rings=8,int slices=12){
 for(int iy=0;iy<rings;++iy){
  const float p0=-1.5707963f+3.14159265f*iy/rings;
  const float p1=-1.5707963f+3.14159265f*(iy+1)/rings;
  for(int ix=0;ix<slices;++ix){
   const float a0=6.2831853f*ix/slices,a1=6.2831853f*(ix+1)/slices;
   auto point=[&](float p,float a){return V3{c.x+rx*std::cos(p)*std::cos(a),c.y+ry*std::sin(p),c.z+rz*std::cos(p)*std::sin(a)};};
   quad(o,point(p0,a0),point(p0,a1),point(p1,a1),point(p1,a0));
  }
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
 const int groundIndex=textureIndex("des_dirt2blend");
 // Legacy blockout ground removed; no substitute primitive is generated.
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
void ensurePlayerCar(Renderer&r){
 if(r.carReady)return;
 std::array<std::vector<Vertex>,5> mesh;
 // A low, wide, mid-engine supercar silhouette: sculpted red body, glass canopy,
 // four rubber tyres, alloy hubs and bright lamps. All geometry is local-space.
 box(mesh[0],0.0f,0.12f,0.0f,1.92f,0.48f,3.72f);
 box(mesh[0],0.0f,0.48f,-1.05f,1.78f,0.30f,1.45f);
 box(mesh[0],0.0f,0.47f,1.10f,1.78f,0.27f,1.32f);
 box(mesh[0],0.0f,0.73f,0.05f,1.34f,0.16f,1.55f);
 // Dark panoramic windscreen and side glazing, with a red roof spine.
 quad(mesh[1],{-0.66f,0.58f,-0.66f},{0.66f,0.58f,-0.66f},{0.53f,1.03f,0.25f},{-0.53f,1.03f,0.25f});
 quad(mesh[1],{-0.53f,1.03f,0.25f},{0.53f,1.03f,0.25f},{0.66f,0.58f,0.82f},{-0.66f,0.58f,0.82f});
 quad(mesh[1],{-0.68f,0.59f,-0.52f},{-0.68f,0.59f,0.62f},{-0.68f,0.91f,0.24f},{-0.68f,0.91f,-0.20f});
 quad(mesh[1],{0.68f,0.59f,0.62f},{0.68f,0.59f,-0.52f},{0.68f,0.91f,-0.20f},{0.68f,0.91f,0.24f});
 box(mesh[0],0.0f,0.99f,0.02f,0.98f,0.08f,0.62f);
 // Wide performance tyres and metallic centres.
 for(float x:{-0.91f,0.91f})for(float z:{-1.18f,1.18f}){
  ellipsoid(mesh[2],{x,0.34f,z},0.34f,0.34f,0.22f,10,16);
  ellipsoid(mesh[3],{x+(x<0?-.205f:.205f),0.34f,z},0.205f,0.205f,0.045f,8,12);
 }
 // Headlamps at the pointed nose, rear light bar and side skirts.
 box(mesh[4],-0.59f,0.48f,-1.88f,0.42f,0.10f,0.035f);
 box(mesh[4],0.59f,0.48f,-1.88f,0.42f,0.10f,0.035f);
 box(mesh[4],0.0f,0.43f,1.88f,1.35f,0.10f,0.04f);
 const std::array<V3,5> colors{{{0.78f,0.025f,0.035f},{0.035f,0.075f,0.11f},{0.018f,0.020f,0.025f},{0.62f,0.66f,0.70f},{1.0f,0.78f,0.34f}}};
 for(size_t i=0;i<mesh.size();++i){auto&v=mesh[i];if(v.empty())continue;auto&p=r.carParts[i];p.color=colors[i];p.count=static_cast<GLsizei>(v.size());glGenBuffers(1,&p.vbo);glBindBuffer(GL_ARRAY_BUFFER,p.vbo);glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_STATIC_DRAW);}
 r.carReady=true;LOGE("Built native Venturas supercar mesh");
}
void render(Renderer&r){
 if(r.display==EGL_NO_DISPLAY||!eglMakeCurrent(r.display,r.surface,r.surface,r.context))return;
 const double now=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
 const float dt=r.previousFrameTime>0.0?static_cast<float>(std::clamp(now-r.previousFrameTime,0.0,0.05)):0.016f;
 r.previousFrameTime=now;r.lastTime=now;
 // Smooth touch-look to remove the abrupt, pixel-dependent camera jumps on phones.
 const float cameraBlend=1.0f-std::exp(-8.0f*dt);
 const float yawDelta=std::remainder(r.cameraYawTarget-r.cameraYaw,6.2831853f);
 r.cameraYaw+=yawDelta*cameraBlend;
 r.cameraPitch+=(r.cameraPitchTarget-r.cameraPitch)*cameraBlend;
 const float moveC=std::cos(r.cameraYaw),moveS=std::sin(r.cameraYaw);
 JoystickInput move{r.joyX*moveC+r.joyY*moveS,-r.joyX*moveS+r.joyY*moveC,r.sprint,r.jump};
 if(!r.player.spawnResolved)r.controller.update(r.player,{},static_cast<float>(dt),r.city.collision());
 if(r.jump&&!r.carToggleLatch){r.carMode=!r.carMode;r.carSpeed=0.0f;}r.carToggleLatch=r.jump;
 if(r.carMode&&r.player.spawnResolved){
  r.cameraYawTarget=r.player.yawRadians;
  const float throttle=std::clamp(-r.joyY,-1.0f,1.0f);
  const float targetSpeed=throttle*15.0f;
  r.carSpeed+=(targetSpeed-r.carSpeed)*(1.0f-std::exp(-(std::fabs(throttle)>0.02f?2.8f:4.5f)*dt));
  r.player.yawRadians+=r.joyX*dt*1.45f*(0.25f+std::min(1.0f,std::fabs(r.carSpeed)/5.0f))*(r.carSpeed<0?-1.0f:1.0f);
  const float dx=std::sin(r.player.yawRadians)*r.carSpeed*dt,dz=-std::cos(r.player.yawRadians)*r.carSpeed*dt;
  const Vec3 moved=r.city.collision().moveWithCollision({r.player.position.x,r.player.position.y,r.player.position.z},{dx,0.0f,dz},0.92f,1.12f);
  r.player.position.x=moved.x;r.player.position.z=moved.z;
  float roadY=0.0f;if(r.city.collision().groundHeightAt(r.player.position.x,r.player.position.z,r.player.position.y+0.7f,3.0f,0.8f,0.7f,roadY))r.player.position.y=roadY+0.06f;
 }else if(!r.carMode){r.controller.update(r.player,move,static_cast<float>(dt),r.city.collision());}
 // Advance the Venturas-authored locomotion clip and restart cleanly on state changes.
 if(r.lastCJAnimation!=r.player.animation){r.lastCJAnimation=r.player.animation;r.animationClock=0.0;}
 if(r.cjAnimationsLoaded)r.animationClock+=dt;
 r.hud.health=std::clamp(r.player.health,0.0f,100.0f);
 r.hud.armour=std::clamp(r.player.armour,0.0f,100.0f);
 r.hud.dollars=r.player.dollars;
 r.sprintEnergy=std::clamp(r.sprintEnergy+(r.sprint&& (std::fabs(r.joyX)+std::fabs(r.joyY)>0.08f)?-24.0f:14.0f)*dt,0.0f,100.0f);
 r.hud.sprint=r.sprintEnergy;
 // Close third-person camera, always anchored to the player and rotated by right-side touch.
 const float cy=std::cos(r.cameraYaw), sy=std::sin(r.cameraYaw);
 // Keep a small, smoothed camera lag so forward locomotion is visibly readable on screen.
 if(!r.cameraFollowReady){r.cameraFollow={r.player.position.x,r.player.position.y,r.player.position.z};r.cameraFollowReady=true;}
 const float followBlend=1.0f-std::exp(-4.5f*static_cast<float>(dt));
 r.cameraFollow.x+=(r.player.position.x-r.cameraFollow.x)*followBlend;
 r.cameraFollow.y+=(r.player.position.y-r.cameraFollow.y)*followBlend;
 r.cameraFollow.z+=(r.player.position.z-r.cameraFollow.z)*followBlend;
 V3 target{r.cameraFollow.x,r.cameraFollow.y+1.20f,r.cameraFollow.z};
 constexpr float followDistance=2.65f;
 V3 cam{target.x-sy*followDistance, target.y+0.92f+r.cameraPitch*2.0f,target.z-cy*followDistance};
 V3 forward=norm(sub(target,cam)),right=norm(cross({0,1,0},forward)),up=norm(cross(forward,right));
 float aspect=static_cast<float>(r.width)/std::max(1,r.height);
 if(!r.worldBuilt)buildWorld(r);
 // The player is rendered exclusively from imported RenderWare model assets.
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
 glUniform1i(r.useTexLoc,0);bindVertexBuffer(r,r.vbo);
 if(!r.vcsModels.empty()&&r.instanceVbo){
  std::vector<WorldInstance> visible;visible.reserve(2048);
  size_t loadBudget=2;
  for(auto&entry:r.vcsModels){
   auto&world=entry.second;world.visibleFirst=static_cast<GLint>(visible.size());world.visibleCount=0;
   bool withinLoadRadius=false;
   for(const auto&instance:world.instances){
    const float dx=instance.rows[3]-cam.x,dy=instance.rows[7]-cam.y,dz=instance.rows[11]-cam.z;
    const float distance2=dx*dx+dy*dy+dz*dz;
    if(distance2<1400.0f*1400.0f)withinLoadRadius=true;
    if(distance2<1200.0f*1200.0f){visible.push_back(instance);++world.visibleCount;}
   }
   if(withinLoadRadius&&!world.attempted&&loadBudget>0){world.attempted=true;loadWorldModel(r,entry.first,world);--loadBudget;}
   if(!withinLoadRadius&&world.loaded)unloadWorldModel(r,world);
  }
  if(!visible.empty()){
   glBindBuffer(GL_ARRAY_BUFFER,r.instanceVbo);glBufferData(GL_ARRAY_BUFFER,visible.size()*sizeof(WorldInstance),visible.data(),GL_DYNAMIC_DRAW);
   glUniform1i(r.useInstancingLoc,1);glUniform1i(r.modelTransformLoc,0);glUniform1i(glGetUniformLocation(r.program,"useSkinning"),0);
   glUniform4f(r.colorLoc,1,1,1,1);
   for(const auto&entry:r.vcsModels){
    const auto&world=entry.second;if(!world.loaded||world.visibleCount<=0)continue;
    const uintptr_t base=static_cast<uintptr_t>(world.visibleFirst)*sizeof(WorldInstance);
    for(const auto&part:world.parts){
     bindVertexBuffer(r,part.vbo);
     glBindBuffer(GL_ARRAY_BUFFER,r.instanceVbo);
     for(GLuint row=0;row<3;++row){
      const GLuint attribute=4+row;glEnableVertexAttribArray(attribute);
      glVertexAttribPointer(attribute,4,GL_FLOAT,GL_FALSE,sizeof(WorldInstance),reinterpret_cast<void*>(base+row*4*sizeof(float)));
      glVertexAttribDivisor(attribute,1);
     }
     glUniform1i(r.useTexLoc,part.texture?1:0);
     if(part.texture){glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,part.texture);}
     glDrawArraysInstanced(GL_TRIANGLES,0,part.count,world.visibleCount);
    }
   }
   for(GLuint attribute=4;attribute<=6;++attribute){glVertexAttribDivisor(attribute,0);glDisableVertexAttribArray(attribute);}
   glUniform1i(r.useInstancingLoc,0);glUniform1i(r.useTexLoc,0);bindVertexBuffer(r,r.vbo);
  }
 }
 glUniform1i(r.useInstancingLoc,0);
 if(!r.carMode&&r.cjModelLoaded&&r.player.spawnResolved){
  glUniform1i(r.modelTransformLoc,1);
  glUniform3f(r.modelPositionLoc,r.player.position.x,r.player.position.y,r.player.position.z);
  glUniform1f(r.modelYawLoc,r.player.yawRadians);glUniform1f(r.modelScaleLoc,r.cjModelScale);glUniform3f(r.modelOffsetLoc,r.cjOffsetX,r.cjOffsetY,r.cjOffsetZ);
  glUniform1i(r.useTexLoc,1);glUniform4f(r.colorLoc,1,1,1,1);
  const AnimationClip*clip=r.cjAnimationsLoaded?chooseCJClip(r):nullptr;
  for(const auto&part:r.cjParts){
   const bool animated=clip&&part.skinVbo!=0&&uploadCJPalette(r,part,clip);
   glUniform1i(glGetUniformLocation(r.program,"useSkinning"),animated?1:0);
   bindVertexBuffer(r,part.vbo);
   if(animated){glBindBuffer(GL_ARRAY_BUFFER,part.skinVbo);glEnableVertexAttribArray(2);glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_FALSE,20,nullptr);glEnableVertexAttribArray(3);glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,20,reinterpret_cast<void*>(4));}
   glUniform1i(r.useTexLoc,part.texture?1:0);
   if(part.texture){glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,part.texture);}
   glDrawArrays(GL_TRIANGLES,0,part.count);
  }
  glUniform1i(glGetUniformLocation(r.program,"useSkinning"),0);
  glUniform1i(r.modelTransformLoc,0);glUniform1i(r.useTexLoc,0);bindVertexBuffer(r,r.vbo);
 }
 if(r.carMode&&r.player.spawnResolved){
  ensurePlayerCar(r);glUniform1i(r.modelTransformLoc,1);glUniform3f(r.modelPositionLoc,r.player.position.x,r.player.position.y,r.player.position.z);
  glUniform1f(r.modelYawLoc,r.player.yawRadians);glUniform1f(r.modelScaleLoc,1.0f);glUniform3f(r.modelOffsetLoc,0.0f,0.0f,0.0f);
  glUniform1i(r.useTexLoc,0);glUniform1i(glGetUniformLocation(r.program,"useSkinning"),0);
  for(const auto&part:r.carParts){if(!part.vbo||part.count<=0)continue;glUniform4f(r.colorLoc,part.color.x,part.color.y,part.color.z,1.0f);bindVertexBuffer(r,part.vbo);glDrawArrays(GL_TRIANGLES,0,part.count);}
  glUniform1i(r.modelTransformLoc,0);glUniform4f(r.colorLoc,1,1,1,1);bindVertexBuffer(r,r.vbo);
 }
 // No substitute humanoid is rendered when the imported GTA model is unavailable.
 auto drawHudSprite=[&](GLuint texture,float x0,float y0,float x1,float y1){
  if(!texture)return;
  const std::vector<Vertex>v{{x0,y0,0,1,0,1},{x1,y0,0,1,1,1},{x1,y1,0,1,1,0},
                              {x0,y0,0,1,0,1},{x1,y1,0,1,1,0},{x0,y1,0,1,0,0}};
  glUniform1i(r.screenSpaceLoc,1);glUniform1i(r.useSkyLoc,0);glUniform1i(r.useTexLoc,1);
  glUniform4f(r.colorLoc,1,1,1,1);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
  glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(v.size()));glUniform1i(r.useTexLoc,0);
 };
 // SA-MP HUD port: no wanted stars; original akacross bar geometry/colours.
 glDisable(GL_DEPTH_TEST);glUniform1i(r.screenSpaceLoc,1);glUniform1i(r.hudClipLoc,0);
 auto drawHud=[&](const std::vector<Vertex>&v,float cr,float cg,float cb,float ca){
  if(v.empty())return;glUniform4f(r.colorLoc,cr,cg,cb,ca);
  glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(v.size()));
 };
 auto addRect=[&](std::vector<Vertex>&v,float x0,float y0,float x1,float y1){rect(v,x0,y0,x1,y1,{});};
 auto addCircle=[&](std::vector<Vertex>&v,float cx,float cy,float rx,float ry,int segments){
  for(int k=0;k<segments;++k){float a0=6.2831853f*k/segments,a1=6.2831853f*(k+1)/segments;
   v.push_back({cx,cy,0,1,0,0});v.push_back({cx+std::cos(a0)*rx,cy+std::sin(a0)*ry,0,1,0,0});
   v.push_back({cx+std::cos(a1)*rx,cy+std::sin(a1)*ry,0,1,0,0});
  }
 };
 auto addRing=[&](std::vector<Vertex>&v,float cx,float cy,float rx,float ry,float inner,int segments){
  for(int k=0;k<segments;++k){float a0=6.2831853f*k/segments,a1=6.2831853f*(k+1)/segments;
   float x0=std::cos(a0),y0=std::sin(a0),x1=std::cos(a1),y1=std::sin(a1);
   v.push_back({cx+x0*rx,cy+y0*ry,0,1,0,0});v.push_back({cx+x1*rx,cy+y1*ry,0,1,0,0});
   v.push_back({cx+x1*rx*inner,cy+y1*ry*inner,0,1,0,0});v.push_back({cx+x0*rx,cy+y0*ry,0,1,0,0});
   v.push_back({cx+x1*rx*inner,cy+y1*ry*inner,0,1,0,0});v.push_back({cx+x0*rx*inner,cy+y0*ry*inner,0,1,0,0});
  }
 };
 auto drawBar=[&](float x,float y,float w,float h,float value,float maxValue,float cr,float cg,float cb){
  std::vector<Vertex> v;addRect(v,x,y,x+w,y+h);drawHud(v,0.0f,0.0f,0.0f,0.92f);
  v.clear();addRect(v,x+0.0025f,y+0.004f,x+w-0.0025f,y+h-0.004f);drawHud(v,0.28f,0.28f,0.28f,0.58f);
  v.clear();float f=std::clamp(value/maxValue,0.0f,1.0f);
  addRect(v,x+0.004f,y+0.006f,x+0.004f+(w-0.008f)*f,y+h-0.006f);drawHud(v,cr,cg,cb,1.0f);
 };
 auto digit=[&](std::vector<Vertex>&v,int n,float x,float y,float w,float h){
  static const unsigned char mask[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
  const float t=w*.17f,mid=y+h*.5f;
  const float seg[7][4]={{x+t,y+h-t,x+w-t,y+h},{x+w-t,mid+t*.15f,x+w,y+h-t},
   {x+w-t,y+t,x+w,mid-t*.15f},{x+t,y,x+w-t,y+t},
   {x,y+t,x+t,mid-t*.15f},{x,y+h-t,x+t,mid+t*.15f},
   {x+t,mid-t*.5f,x+w-t,mid+t*.5f}};
  for(int k=0;k<7;++k)if(mask[n%10]&(1<<k))addRect(v,seg[k][0],seg[k][1],seg[k][2],seg[k][3]);
 };
 std::vector<Vertex> hudv;
 // One original GTA fist sprite, with only health and armour directly below.
 drawHudSprite(r.hudFistTexture,0.820f,0.805f,0.940f,0.955f);
 drawBar(0.790f,0.755f,0.150f,0.034f,r.hud.health,100.0f,1.0f,0.0f,0.0f);
 drawBar(0.790f,0.708f,0.150f,0.034f,r.hud.armour,100.0f,1.0f,1.0f,1.0f);
 // Round live minimap, using the SA-MP Mobile native circular radar mask.
 const float mapCx=-0.785f,mapCy=0.735f,mapRadius=0.175f,mapRadiusX=mapRadius/aspect,mapScaleX=mapRadiusX/58.0f,mapScaleY=mapRadius/58.0f;
 glUniform1i(r.hudClipLoc,1);glUniform2f(r.hudClipCenterLoc,mapCx,mapCy);glUniform1f(r.hudClipRadiusLoc,mapRadius*0.965f);glUniform1f(r.hudClipAspectLoc,aspect);
 drawHudSprite(r.hudRadarTexture,mapCx-mapRadiusX,mapCy-mapRadius,mapCx+mapRadiusX,mapCy+mapRadius);
 auto mapPoint=[&](float wx,float wz){
  const float dx=wx-r.player.position.x,dz=wz-r.player.position.z;
  const float heading=r.player.yawRadians;
  const float mx=(dx*std::cos(heading)-dz*std::sin(heading))*mapScaleX;
  const float my=(dx*std::sin(heading)+dz*std::cos(heading))*mapScaleY;
  return std::pair<float,float>{mapCx+mx,mapCy+my};
 };
 std::vector<Vertex> mapRoads,mapBuildings;
 auto mapQuad=[&](std::vector<Vertex>&out,float x,float z,float sx,float sz){
  const float hx=sx*.5f,hz=sz*.5f;const float wx[4]={-hx,hx,hx,-hx},wz[4]={-hz,-hz,hz,hz};
  Vertex vv[6];const int order[6]={0,1,2,0,2,3};
  for(int q=0;q<6;++q){int k=order[q];auto p=mapPoint(x+wx[k],z+wz[k]);vv[q]={p.first,p.second,0,1,0,0};}
  out.insert(out.end(),vv,vv+6);
 };
 for(const auto&e:r.city.elements()){
  if(e.type!=CityElementType::Road&&e.type!=CityElementType::BuildingLot)continue;
  const float dx=e.center.x-r.player.position.x,dz=e.center.z-r.player.position.z;
  if(dx*dx+dz*dz>58.0f*58.0f)continue;
  if(e.type==CityElementType::Road)mapQuad(mapRoads,e.center.x,e.center.z,e.size.x,e.size.z);
  else mapQuad(mapBuildings,e.center.x,e.center.z,e.size.x,e.size.z);
 }
 // Plot the actual imported SA-MP world placements on the native GTA radar disc.
 for(const auto&entry:r.vcsModels)for(const auto&instance:entry.second.instances){
  const float wx=instance.rows[3],wz=instance.rows[11];
  const float dx=wx-r.player.position.x,dz=wz-r.player.position.z;
  if(dx*dx+dz*dz<=58.0f*58.0f)mapQuad(mapBuildings,wx,wz,1.8f,1.8f);
 }
 drawHud(mapBuildings,0.17f,0.21f,0.19f,0.96f);drawHud(mapRoads,0.72f,0.73f,0.76f,1.0f);
 hudv.clear();const float arrowA=0.0f; // Player marker stays upright while the map rotates with Cesar's heading.
 const float ax0=mapCx+std::sin(arrowA)*0.018f,ay0=mapCy+std::cos(arrowA)*0.018f;
 const float bx0=mapCx+std::cos(arrowA)*0.010f-std::sin(arrowA)*0.010f;
 const float by0=mapCy-std::sin(arrowA)*0.010f-std::cos(arrowA)*0.010f;
 const float cx0=mapCx-std::cos(arrowA)*0.010f-std::sin(arrowA)*0.010f;
 const float cy0=mapCy+std::sin(arrowA)*0.010f-std::cos(arrowA)*0.010f;
 hudv.push_back({ax0,ay0,0,1,0,0});hudv.push_back({bx0,by0,0,1,0,0});hudv.push_back({cx0,cy0,0,1,0,0});
 drawHud(hudv,1.0f,1.0f,1.0f,1.0f);glUniform1i(r.hudClipLoc,0);
 // SA-MP Mobile on-foot analogue layout from TouchDefaultPhoneWidescreen.cfg.
 const float joyCx=-0.71875f,joyCy=-0.50893f,joyRy=0.17857f,joyRx=joyRy/aspect;
 hudv.clear();addCircle(hudv,joyCx,joyCy,joyRx,joyRy,40);drawHud(hudv,0.035f,0.045f,0.055f,r.joystick?0.48f:0.24f);
 hudv.clear();addRing(hudv,joyCx,joyCy,joyRx,joyRy,0.84f,40);drawHud(hudv,0.62f,0.66f,0.70f,r.joystick?0.58f:0.28f);
 const float thumbX=joyCx+r.joyX*joyRx*0.60f,thumbY=joyCy-r.joyY*joyRy*0.60f;
 hudv.clear();addCircle(hudv,thumbX,thumbY,joyRx*0.34f,joyRy*0.34f,32);drawHud(hudv,0.68f,0.72f,0.76f,r.joystick?0.72f:0.34f);
 hudv.clear();addRing(hudv,thumbX,thumbY,joyRx*0.34f,joyRy*0.34f,0.82f,32);drawHud(hudv,0.12f,0.14f,0.16f,r.joystick?0.82f:0.38f);
 // SA-MP Mobile WIDGET_POSITION_SPRINT_AND_BASKETBALL_JUMP
 // Ported from TouchDefaultPhoneWidescreen.cfg (520,348; 120x100 in 640x448 space).
 // Convert the exact SA-MP Mobile widget rectangle (520,348,120,100)
 // from its 640x448 layout to NDC using the rectangle centre, not its origin.
 const float jumpCx=0.8125f,jumpCy=-0.7768f,jumpRx=0.1875f/aspect,jumpRy=0.2232f;
 hudv.clear();addCircle(hudv,jumpCx,jumpCy,jumpRx,jumpRy,40);drawHud(hudv,0.035f,0.045f,0.055f,r.jump?0.72f:0.48f);
 hudv.clear();addRing(hudv,jumpCx,jumpCy,jumpRx,jumpRy,0.84f,40);drawHud(hudv,0.62f,0.66f,0.70f,r.jump?0.82f:0.54f);
 hudv.clear();addRect(hudv,jumpCx-jumpRx*0.12f,jumpCy-jumpRy*0.34f,jumpCx+jumpRx*0.12f,jumpCy+jumpRy*0.34f);
 addRect(hudv,jumpCx-jumpRx*0.34f,jumpCy-jumpRy*0.10f,jumpCx+jumpRx*0.34f,jumpCy+jumpRy*0.10f);
 drawHud(hudv,1.0f,1.0f,1.0f,0.92f);
 // Dedicated SA-MP-style sprint touch control beside the jump button.
 const float sprintCx=0.575f,sprintCy=-0.7768f,sprintRx=0.105f/aspect,sprintRy=0.125f;
 hudv.clear();addCircle(hudv,sprintCx,sprintCy,sprintRx,sprintRy,40);drawHud(hudv,0.035f,0.045f,0.055f,r.sprint?0.76f:0.42f);
 hudv.clear();addRing(hudv,sprintCx,sprintCy,sprintRx,sprintRy,0.84f,40);drawHud(hudv,0.62f,0.66f,0.70f,r.sprint?0.86f:0.48f);
 hudv.clear();
 for(int k=0;k<3;++k){const float bx=sprintCx+(k-1)*sprintRx*0.28f;addRect(hudv,bx-sprintRx*0.075f,sprintCy-sprintRy*0.28f,bx+sprintRx*0.075f,sprintCy+sprintRy*(0.12f+k*0.10f));}
 drawHud(hudv,1.0f,1.0f,1.0f,0.92f);
 glEnable(GL_DEPTH_TEST);eglSwapBuffers(r.display,r.surface);
}
void shutdown(Renderer&r){
 if(r.display!=EGL_NO_DISPLAY){eglMakeCurrent(r.display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
  for(auto t:r.textures)if(t)glDeleteTextures(1,&t);for(auto&p:r.cjParts){if(p.texture)glDeleteTextures(1,&p.texture);if(p.vbo)glDeleteBuffers(1,&p.vbo);if(p.skinVbo)glDeleteBuffers(1,&p.skinVbo);}r.cjParts.clear();r.cjModelLoaded=false;for(auto&entry:r.vcsModels)unloadWorldModel(r,entry.second);r.vcsModels.clear();for(const auto&texture:r.worldTextureCache)if(texture.second.id)glDeleteTextures(1,&texture.second.id);r.worldTextureCache.clear();if(r.instanceVbo)glDeleteBuffers(1,&r.instanceVbo);r.instanceVbo=0;if(r.skyTexture)glDeleteTextures(1,&r.skyTexture);if(r.hudRadarTexture)glDeleteTextures(1,&r.hudRadarTexture);if(r.hudFistTexture)glDeleteTextures(1,&r.hudFistTexture);if(r.hudNorthTexture)glDeleteTextures(1,&r.hudNorthTexture);if(r.worldVbo)glDeleteBuffers(1,&r.worldVbo);if(r.boneUbo)glDeleteBuffers(1,&r.boneUbo);if(r.vbo)glDeleteBuffers(1,&r.vbo);if(r.vao)glDeleteVertexArrays(1,&r.vao);if(r.program)glDeleteProgram(r.program);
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
  if(x>r->width*0.80f&&y>r->height*0.76f&&r->jumpPointer<0){r->jump=true;r->jumpPointer=id;}
  else if(x>r->width*0.55f&&x<r->width*0.79f&&y>r->height*0.76f&&r->sprintPointer<0){r->sprint=true;r->sprintPointer=id;}
  else if(x>r->width*0.82f&&y<r->height*0.38f&&r->attackPointer<0){r->attack=true;r->attackPointer=id;}
  else if(x<r->width*0.42f&&y>r->height*0.48f&&r->joystickPointer<0){
   r->joystick=true;r->joystickPointer=id;
   // Anchor the virtual stick to the actual finger-down point. A hard-coded
   // screen origin can differ from Android's touch coordinate space on devices
   // with insets/scaling, leaving the walk animation active with zero movement.
   r->joyOriginX=x;r->joyOriginY=y;r->joyX=0.0f;r->joyY=0.0f;
  }
  else if(r->cameraPointer<0){r->cameraDrag=true;r->cameraPointer=id;r->cameraLastX=x;r->cameraLastY=y;}
  return 1;
 }
 if(masked==AMOTION_EVENT_ACTION_MOVE){
  int ji=findIndex(r->joystickPointer);
  if(ji>=0){
   const float x=AMotionEvent_getX(e,ji),y=AMotionEvent_getY(e,ji);
   const float radius=std::max(1.0f,static_cast<float>(r->height)*0.115f);
   const float dx=(x-r->joyOriginX)/radius,dy=(y-r->joyOriginY)/radius;
   const float magnitude=std::sqrt(dx*dx+dy*dy);
   const float response=std::clamp(magnitude,0.0f,1.0f);
   const float inv=magnitude>0.0001f?1.0f/magnitude:0.0f;
   r->joyX=dx*inv*response;r->joyY=dy*inv*response;
  }
  int ci=findIndex(r->cameraPointer);
  if(ci>=0){float x=AMotionEvent_getX(e,ci),y=AMotionEvent_getY(e,ci);const float yawSensitivity=6.2831853f/std::max(1,r->width)*1.10f;
   const float pitchSensitivity=3.1415927f/std::max(1,r->height)*0.85f;
   r->cameraYawTarget-=(x-r->cameraLastX)*yawSensitivity;
   r->cameraPitchTarget=std::clamp(r->cameraPitchTarget-(y-r->cameraLastY)*pitchSensitivity,-0.35f,0.75f);r->cameraLastX=x;r->cameraLastY=y;}
  return 1;
 }
 if(masked==AMOTION_EVENT_ACTION_POINTER_UP||masked==AMOTION_EVENT_ACTION_UP||masked==AMOTION_EVENT_ACTION_CANCEL){
  int id=AMotionEvent_getPointerId(e,ai);
  if(id==r->joystickPointer){r->joystickPointer=-1;r->joystick=false;r->joyX=0;r->joyY=0;}
  if(id==r->cameraPointer){r->cameraPointer=-1;r->cameraDrag=false;}
  if(id==r->attackPointer){r->attackPointer=-1;r->attack=false;}
  if(id==r->sprintPointer){r->sprintPointer=-1;r->sprint=false;}
  if(id==r->jumpPointer){r->jumpPointer=-1;r->jump=false;}
  if(masked==AMOTION_EVENT_ACTION_UP||masked==AMOTION_EVENT_ACTION_CANCEL){r->joystickPointer=-1;r->cameraPointer=-1;r->attackPointer=-1;r->sprintPointer=-1;r->jumpPointer=-1;r->jump=false;r->attack=false;r->joystick=false;r->cameraDrag=false;r->sprint=false;r->joyX=0;r->joyY=0;}
  return 1;
 }
 return 1;
}
}
void android_main(android_app*app){app_dummy();Renderer r{};r.assets=app->activity->assetManager;r.activity=app->activity;app->userData=&r;app->onAppCmd=command;app->onInputEvent=input;
 while(true){int events=0;android_poll_source*source=nullptr;while(ALooper_pollOnce(r.display==EGL_NO_DISPLAY?-1:0,nullptr,&events,reinterpret_cast<void**>(&source))>=0){if(source)source->process(app,source);if(app->destroyRequested){shutdown(r);return;}}
  if(r.display!=EGL_NO_DISPLAY)render(r);
 }
}