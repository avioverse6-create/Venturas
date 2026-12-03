#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <cmath>
#include <cstdint>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "Venturas", __VA_ARGS__)

namespace {
struct Renderer {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int width = 0, height = 0;
    GLuint program = 0, vao = 0, vbo = 0;
    float playerX = 0.0f, playerZ = 0.0f;
    bool dragging = false;
    float lastX = 0.0f, lastY = 0.0f;
};

GLuint compile(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0; glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]{}; glGetShaderInfoLog(shader, sizeof(log), nullptr, log); LOGE("Shader: %s", log); }
    return shader;
}

bool init(Renderer& r, ANativeWindow* window) {
    r.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (r.display == EGL_NO_DISPLAY || !eglInitialize(r.display, nullptr, nullptr)) return false;
    const EGLint attrs[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,16,EGL_NONE};
    EGLConfig config{}; EGLint count=0;
    eglChooseConfig(r.display, attrs, &config, 1, &count);
    if (!count) return false;
    const EGLint ctxAttrs[] = {EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    r.context = eglCreateContext(r.display, config, EGL_NO_CONTEXT, ctxAttrs);
    r.surface = eglCreateWindowSurface(r.display, config, window, nullptr);
    if (r.context == EGL_NO_CONTEXT || r.surface == EGL_NO_SURFACE ||
        !eglMakeCurrent(r.display, r.surface, r.surface, r.context)) return false;
    eglQuerySurface(r.display, r.surface, EGL_WIDTH, &r.width);
    eglQuerySurface(r.display, r.surface, EGL_HEIGHT, &r.height);

    const char* vs = "#version 300 es\nlayout(location=0) in vec3 p; layout(location=1) in vec3 c; out vec3 color; void main(){gl_Position=vec4(p,1.0);color=c;}";
    const char* fs = "#version 300 es\nprecision mediump float; in vec3 color; out vec4 o; void main(){o=vec4(color,1.0);}";
    GLuint v=compile(GL_VERTEX_SHADER,vs), f=compile(GL_FRAGMENT_SHADER,fs);
    r.program=glCreateProgram(); glAttachShader(r.program,v); glAttachShader(r.program,f); glLinkProgram(r.program);
    glDeleteShader(v); glDeleteShader(f);
    const float vertices[] = {
      -0.95f,-0.72f,0, .13f,.16f,.18f,  0.95f,-0.72f,0, .13f,.16f,.18f, 0.95f,-0.48f,0, .13f,.16f,.18f,
      -0.95f,-0.72f,0, .13f,.16f,.18f,  0.95f,-0.48f,0, .13f,.16f,.18f,-0.95f,-0.48f,0, .13f,.16f,.18f,
      -0.82f,-0.42f,0, .72f,.42f,.24f, -0.35f,-0.42f,0, .72f,.42f,.24f, -0.35f,0.50f,0, .72f,.42f,.24f,
      -0.82f,-0.42f,0, .72f,.42f,.24f, -0.35f,0.50f,0, .72f,.42f,.24f, -0.82f,0.50f,0, .72f,.42f,.24f,
       0.05f,-0.42f,0, .78f,.72f,.48f,  0.55f,-0.42f,0, .78f,.72f,.48f,  0.55f,0.68f,0, .78f,.72f,.48f,
       0.05f,-0.42f,0, .78f,.72f,.48f,  0.55f,0.68f,0, .78f,.72f,.48f,  0.05f,0.68f,0, .78f,.72f,.48f
    };
    glGenVertexArrays(1,&r.vao); glBindVertexArray(r.vao);
    glGenBuffers(1,&r.vbo); glBindBuffer(GL_ARRAY_BUFFER,r.vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),nullptr); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),reinterpret_cast<void*>(3*sizeof(float))); glEnableVertexAttribArray(1);
    glEnable(GL_DEPTH_TEST); glViewport(0,0,r.width,r.height);
    return true;
}

void draw(Renderer& r) {
    if (r.display==EGL_NO_DISPLAY || !eglMakeCurrent(r.display,r.surface,r.surface,r.context)) return;
    glViewport(0,0,r.width,r.height);
    glClearColor(0.48f,0.67f,0.78f,1.0f); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(r.program); glBindVertexArray(r.vao); glDrawArrays(GL_TRIANGLES,0,18);
    eglSwapBuffers(r.display,r.surface);
}
void shutdown(Renderer& r) {
    if(r.display!=EGL_NO_DISPLAY){eglMakeCurrent(r.display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
      if(r.vbo)glDeleteBuffers(1,&r.vbo); if(r.vao)glDeleteVertexArrays(1,&r.vao); if(r.program)glDeleteProgram(r.program);
      if(r.context!=EGL_NO_CONTEXT)eglDestroyContext(r.display,r.context);
      if(r.surface!=EGL_NO_SURFACE)eglDestroySurface(r.display,r.surface);
      eglTerminate(r.display);}
    r={};
}
void command(android_app* app, int32_t cmd) {
    auto* r=static_cast<Renderer*>(app->userData);
    if(cmd==APP_CMD_INIT_WINDOW && app->window){if(!init(*r,app->window))LOGE("EGL init failed");}
    else if(cmd==APP_CMD_TERM_WINDOW)shutdown(*r);
}
int32_t input(android_app* app, AInputEvent* event) {
    auto* r=static_cast<Renderer*>(app->userData);
    if(AInputEvent_getType(event)!=AINPUT_EVENT_TYPE_MOTION)return 0;
    const int action=AMotionEvent_getAction(event)&AMOTION_EVENT_ACTION_MASK;
    const float x=AMotionEvent_getX(event,0), y=AMotionEvent_getY(event,0);
    if(action==AMOTION_EVENT_ACTION_DOWN){r->dragging=true;r->lastX=x;r->lastY=y;return 1;}
    if(action==AMOTION_EVENT_ACTION_MOVE && r->dragging){r->playerX+=(x-r->lastX)/static_cast<float>(r->width)*2.0f;r->playerZ+=(y-r->lastY)/static_cast<float>(r->height)*2.0f;r->lastX=x;r->lastY=y;return 1;}
    if(action==AMOTION_EVENT_ACTION_UP || action==AMOTION_EVENT_ACTION_CANCEL){r->dragging=false;return 1;}
    return 1;
}
}
void android_main(android_app* app) {
    app_dummy();
    Renderer renderer{}; app->userData=&renderer; app->onAppCmd=command; app->onInputEvent=input;
    while(true){int events=0; android_poll_source* source=nullptr;
      while(ALooper_pollOnce(renderer.display==EGL_NO_DISPLAY?-1:0,nullptr,&events,reinterpret_cast<void**>(&source))>=0){
        if(source)source->process(app,source); if(app->destroyRequested){shutdown(renderer);return;}
      }
      if(renderer.display!=EGL_NO_DISPLAY)draw(renderer);
    }
}
