#pragma once
#include "fo3-save-preview.h"

namespace fqpreview {
// GLES fallback only, called once between the film pass and the HUD.
inline void CaptureEye(GLuint eye,int width,int height) {
    constexpr int w=Width,h=Height;
    const int x=(width-std::min(width,height*w/h))/2;
    const int y=(height-std::min(height,width*h/w))/2;
    auto shot=Take();
    std::vector<uint8_t> pixels(Pixels*4);
    GLint read=0,draw=0,render=0,pack=0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
    glGetIntegerv(GL_RENDERBUFFER_BINDING,&render);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);
    const bool clip=glIsEnabled(GL_SCISSOR_TEST);
    GLuint dest=0,colour=0;
    glGenFramebuffers(1,&dest);
    glGenRenderbuffers(1,&colour);
    glBindRenderbuffer(GL_RENDERBUFFER,colour);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,w,h);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,dest);
    glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,colour);
    bool ok=dest && colour && glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    if(ok){
        if(clip)glDisable(GL_SCISSOR_TEST);
        glBlitFramebuffer(x,height-y,width-x,y,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_LINEAR);
        if(clip)glEnable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,dest);
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        ok=glGetError()==GL_NO_ERROR;
        glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
    glBindRenderbuffer(GL_RENDERBUFFER,render);
    glDeleteFramebuffers(1,&dest);
    glDeleteRenderbuffers(1,&colour);
    if(ok)try {
        writer=std::async(std::launch::async,[shot=std::move(shot),pixels=std::move(pixels)]{
            std::vector<uint8_t> rgb(Pixels*3);
            for(size_t i=0;i<Pixels;++i)
                for(size_t c=0;c<3;++c)rgb[3*i+c]=Display(pixels[4*i+c]/255.f);
            WriteImage(shot,rgb);
        });
    } catch(const std::exception& e) {
        Q6H_LOGE("GLES save preview skipped: %s",e.what());
    }
}
}
