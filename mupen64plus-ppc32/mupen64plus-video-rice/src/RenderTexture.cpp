/*
Copyright (C) 2005 Rice1964

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

#include <stddef.h>
#include <stdio.h>
#include <algorithm>
#include <string.h>

#include "Debugger.h"
#include "FrameBuffer.h"
#include "OGLTexture.h"
#include "RenderTexture.h"
#include "Texture.h"
#include "TextureManager.h"
#include "osal_opengl.h"
#include "Video.h"
#include "FrameBuffer.h"

#ifndef USE_GLES
// Framebuffer object functions (OpenGL 3.0 / ARB_framebuffer_object), loaded
// on first use through the core's video extension
namespace {
struct FboFuncs
{
    PFNGLGENFRAMEBUFFERSPROC         genFramebuffers;
    PFNGLDELETEFRAMEBUFFERSPROC      deleteFramebuffers;
    PFNGLBINDFRAMEBUFFERPROC         bindFramebuffer;
    PFNGLFRAMEBUFFERTEXTURE2DPROC    framebufferTexture2D;
    PFNGLGENRENDERBUFFERSPROC        genRenderbuffers;
    PFNGLDELETERENDERBUFFERSPROC     deleteRenderbuffers;
    PFNGLBINDRENDERBUFFERPROC        bindRenderbuffer;
    PFNGLRENDERBUFFERSTORAGEPROC     renderbufferStorage;
    PFNGLFRAMEBUFFERRENDERBUFFERPROC framebufferRenderbuffer;
    PFNGLCHECKFRAMEBUFFERSTATUSPROC  checkFramebufferStatus;
    bool ok;
};

FboFuncs &Fbo()
{
    static FboFuncs f;
    static bool loaded = false;
    if (!loaded)
    {
        loaded = true;
#define LOAD_FBO(member, type, name) f.member = (type) CoreVideo_GL_GetProcAddress(name)
        LOAD_FBO(genFramebuffers,         PFNGLGENFRAMEBUFFERSPROC,         "glGenFramebuffers");
        LOAD_FBO(deleteFramebuffers,      PFNGLDELETEFRAMEBUFFERSPROC,      "glDeleteFramebuffers");
        LOAD_FBO(bindFramebuffer,         PFNGLBINDFRAMEBUFFERPROC,         "glBindFramebuffer");
        LOAD_FBO(framebufferTexture2D,    PFNGLFRAMEBUFFERTEXTURE2DPROC,    "glFramebufferTexture2D");
        LOAD_FBO(genRenderbuffers,        PFNGLGENRENDERBUFFERSPROC,        "glGenRenderbuffers");
        LOAD_FBO(deleteRenderbuffers,     PFNGLDELETERENDERBUFFERSPROC,     "glDeleteRenderbuffers");
        LOAD_FBO(bindRenderbuffer,        PFNGLBINDRENDERBUFFERPROC,        "glBindRenderbuffer");
        LOAD_FBO(renderbufferStorage,     PFNGLRENDERBUFFERSTORAGEPROC,     "glRenderbufferStorage");
        LOAD_FBO(framebufferRenderbuffer, PFNGLFRAMEBUFFERRENDERBUFFERPROC, "glFramebufferRenderbuffer");
        LOAD_FBO(checkFramebufferStatus,  PFNGLCHECKFRAMEBUFFERSTATUSPROC,  "glCheckFramebufferStatus");
#undef LOAD_FBO
        f.ok = f.genFramebuffers && f.deleteFramebuffers && f.bindFramebuffer && f.framebufferTexture2D &&
               f.genRenderbuffers && f.deleteRenderbuffers && f.bindRenderbuffer && f.renderbufferStorage &&
               f.framebufferRenderbuffer && f.checkFramebufferStatus;
        if (!f.ok)
            DebugMessage(M64MSG_WARNING, "Render-to-texture disabled: framebuffer objects not available");
    }
    return f;
}
} // namespace
#endif

// ===========================================================================
COGLRenderTexture::COGLRenderTexture(int width, int height, RenderTextureInfo* pInfo, TextureUsage usage)
    :   CRenderTexture(width, height, pInfo, usage),
        m_pOGLTexture(NULL)
{
    // AS_RENDER_TARGET also gets a texture: the texture manager may hand out
    // txtEntry.pTexture of an active render texture, it must not be NULL
    if( usage == AS_BACK_BUFFER_SAVE || usage == AS_RENDER_TARGET )
    {
        m_pTexture = m_pOGLTexture = new COGLTexture(width, height, usage);
        if( !m_pTexture )
        {
            TRACE0("Error to create OGL render_texture");
            SAFE_DELETE(m_pTexture);
        }
    }

    m_width = width;
    m_height = height;
    m_beingRendered = false;

    m_fbo = m_fboColorTex = m_fboDepth = 0;
    m_fboWidth = m_fboHeight = 0;
    m_widthCreated = width;
    m_heightCreated = height;
}

COGLRenderTexture::~COGLRenderTexture()
{
    if( m_beingRendered )
    {
        g_pFrameBufferManager->CloseRenderTexture(false);
        SetAsRenderTarget(false);
    }

    ShutdownPBuffer();
    DestroyFBO();
    SAFE_DELETE(m_pTexture);
    m_pOGLTexture = NULL;
    m_beingRendered = false;
}

bool COGLRenderTexture::InitPBuffer( void )
{
    return true;
}

void COGLRenderTexture::ShutdownPBuffer(void)
{
}

bool COGLRenderTexture::CreateFBO(void)
{
#ifndef USE_GLES
    FboFuncs &f = Fbo();
    if (!f.ok)
        return false;

    // Same size as the default framebuffer: the OGL renderer computes viewport,
    // scissor and vertex positions from the window size and the status bar.
    m_fboWidth = windowSetting.uDisplayWidth;
    m_fboHeight = windowSetting.uDisplayHeight + windowSetting.statusBarHeightToUse;
    if (m_fboWidth <= 0 || m_fboHeight <= 0)
        return false;

    GLint oldTex = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTex);
    glGenTextures(1, &m_fboColorTex);
    glBindTexture(GL_TEXTURE_2D, m_fboColorTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_fboWidth, m_fboHeight, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, NULL);
    glBindTexture(GL_TEXTURE_2D, oldTex);

    f.genRenderbuffers(1, &m_fboDepth);
    f.bindRenderbuffer(GL_RENDERBUFFER, m_fboDepth);
    f.renderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, m_fboWidth, m_fboHeight);
    f.bindRenderbuffer(GL_RENDERBUFFER, 0);

    f.genFramebuffers(1, &m_fbo);
    f.bindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    f.framebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_fboColorTex, 0);
    f.framebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_fboDepth);
    GLenum status = f.checkFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        DebugMessage(M64MSG_WARNING, "Render-to-texture: framebuffer object incomplete (0x%04x)", status);
        f.bindFramebuffer(GL_FRAMEBUFFER, 0);
        DestroyFBO();
        return false;
    }

    // start from a cleared buffer, like a freshly allocated N64 buffer
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f.bindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
#else
    return false;
#endif
}

void COGLRenderTexture::DestroyFBO(void)
{
#ifndef USE_GLES
    FboFuncs &f = Fbo();
    if (m_fbo && f.ok)
        f.deleteFramebuffers(1, &m_fbo);
    if (m_fboDepth && f.ok)
        f.deleteRenderbuffers(1, &m_fboDepth);
    if (m_fboColorTex)
        glDeleteTextures(1, &m_fboColorTex);
#endif
    m_fbo = m_fboColorTex = m_fboDepth = 0;
}

bool COGLRenderTexture::SetAsRenderTarget(bool enable)
{
#ifndef USE_GLES
    if (m_usage != AS_RENDER_TARGET)
        return true;

    FboFuncs &f = Fbo();
    if (enable)
    {
        if (m_fbo == 0 && !CreateFBO())
            return false;
        if (RiceFBDebug() && m_pInfo != NULL)
            fprintf(stderr, "Rice FB: render to texture at RDRAM 0x%08X, %ux%u\n",
                    m_pInfo->CI_Info.dwAddr, m_pInfo->N64Width, m_pInfo->N64Height);
        f.bindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        m_beingRendered = true;
    }
    else
    {
        if (m_fbo && f.ok)
            f.bindFramebuffer(GL_FRAMEBUFFER, 0);
        if (m_beingRendered && m_pTexture != NULL)
            CopyToTexture(m_pTexture);  // keep its own texture up to date for sampling
        m_beingRendered = false;
    }
    return true;
#else
    return true;
#endif
}

// Reads the top-left width x height pixels of the FBO, rows top-down.
// asARGBWords: u32 A8R8G8B8 values (texture data), otherwise B,G,R,A bytes
// (the layout CopyBufferToRDRAM reads).
bool COGLRenderTexture::ReadPixels(std::vector<uint8> &buf, uint32 &width, uint32 &height, bool asARGBWords)
{
#ifndef USE_GLES
    FboFuncs &f = Fbo();
    if (m_fbo == 0 || !f.ok)
        return false;
    if (width > (uint32)m_fboWidth) width = m_fboWidth;
    if (height > (uint32)m_fboHeight) height = m_fboHeight;
    if (width == 0 || height == 0)
        return false;

    std::vector<uint8> tmp(width * height * 4);
    GLint oldRead = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &oldRead);
    f.bindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    // N64 row 0 is at the top of the viewport, i.e. GL row m_fboHeight-1
    glReadPixels(0, m_fboHeight - height, width, height, GL_BGRA,
                 asARGBWords ? GL_UNSIGNED_INT_8_8_8_8_REV : GL_UNSIGNED_BYTE, &tmp[0]);
    f.bindFramebuffer(GL_READ_FRAMEBUFFER, oldRead);

    buf.resize(width * height * 4);
    const uint32 pitch = width * 4;
    for (uint32 y = 0; y < height; y++)
        memcpy(&buf[y * pitch], &tmp[(height - 1 - y) * pitch], pitch);
    return true;
#else
    return false;
#endif
}

void COGLRenderTexture::LoadTexture(TxtrCacheEntry* pEntry)
{
    if (pEntry != NULL)
        CopyToTexture(pEntry->pTexture);
}

void COGLRenderTexture::CopyToTexture(CTexture *pTexture)
{
    if (m_usage != AS_RENDER_TARGET || pTexture == NULL || m_pInfo == NULL)
        return;

    uint32 width = m_pInfo->bufferWidth;
    uint32 height = m_pInfo->knownHeight ? m_pInfo->bufferHeight : (uint32)(m_pInfo->maxUsedHeight * m_pInfo->scaleY);
    std::vector<uint8> buf;
    if (!ReadPixels(buf, width, height, true))
        return;

    DrawInfo di;
    if (!pTexture->StartUpdate(&di))
        return;
    uint32 w = std::min<uint32>(width, di.dwCreatedWidth);
    uint32 h = std::min<uint32>(height, di.dwCreatedHeight);
    for (uint32 y = 0; y < h; y++)
        memcpy((uint8*)di.lpSurface + y * di.lPitch, &buf[y * width * 4], w * 4);
    pTexture->EndUpdate(&di);
}

void COGLRenderTexture::StoreToRDRAM(int infoIdx)
{
    if (m_usage != AS_RENDER_TARGET || m_pInfo == NULL)
        return;

    RenderTextureInfo &info = *m_pInfo;
    uint32 n64Height = info.knownHeight ? info.N64Height : (uint32)info.maxUsedHeight;
    if (info.N64Width == 0 || n64Height == 0)
        return;
    uint32 bufWidth = info.bufferWidth;
    uint32 bufHeight = (uint32)(n64Height * info.scaleY + 0.5f);

    std::vector<uint8> buf;
    if (!ReadPixels(buf, bufWidth, bufHeight, false))   // may clamp to the FBO size
        return;

    if (RiceFBDebug())
        fprintf(stderr, "Rice FB: render texture -> RDRAM 0x%08X fmt %u siz %u %ux%u (buffer %ux%u)\n",
                info.CI_Info.dwAddr, info.CI_Info.dwFormat, info.CI_Info.dwSize, info.N64Width, n64Height, bufWidth, bufHeight);
    g_pFrameBufferManager->CopyBufferToRDRAM(info.CI_Info.dwAddr, info.CI_Info.dwFormat, info.CI_Info.dwSize,
        info.N64Width, n64Height, bufWidth, bufHeight, 0xFFFFFFFF, 0xFFFFFFFF, info.N64Width,
        TEXTURE_FMT_A8R8G8B8, &buf[0], bufWidth * 4);
}

