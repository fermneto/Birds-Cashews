#pragma once
// OpenGL 3.3 core em todos os sistemas.
// Linux e macOS exportam as funcoes modernas direto da biblioteca do sistema. O opengl32.dll do Windows
// so exporta o OpenGL 1.1: o resto vem do driver, buscado em tempo de execucao por loadGlFunctions.
#ifdef _WIN32
#include <SDL_opengl.h>
// O windows.h define near e far como macros vazias (heranca do Windows 16 bits), o que quebra
// variaveis com esses nomes em qualquer arquivo que o inclua depois.
#undef near
#undef far

// Funcoes acima do OpenGL 1.1 que o jogo usa. Para chamar outra, acrescente aqui.
#define BIRDS_GL_FUNCTIONS(X)                                                                   \
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture)                                                  \
    X(PFNGLATTACHSHADERPROC, glAttachShader)                                                    \
    X(PFNGLBINDBUFFERPROC, glBindBuffer)                                                        \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer)                                              \
    X(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer)                                            \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray)                                              \
    X(PFNGLBUFFERDATAPROC, glBufferData)                                                        \
    X(PFNGLCOMPILESHADERPROC, glCompileShader)                                                  \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram)                                                  \
    X(PFNGLCREATESHADERPROC, glCreateShader)                                                    \
    X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers)                                                  \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers)                                        \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram)                                                  \
    X(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers)                                      \
    X(PFNGLDELETESHADERPROC, glDeleteShader)                                                    \
    X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays)                                        \
    X(PFNGLDRAWARRAYSINSTANCEDPROC, glDrawArraysInstanced)                                      \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray)                              \
    X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer)                              \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D)                                    \
    X(PFNGLGENBUFFERSPROC, glGenBuffers)                                                        \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers)                                              \
    X(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers)                                            \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays)                                              \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog)                                          \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv)                                                    \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog)                                            \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv)                                                      \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation)                                        \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram)                                                      \
    X(PFNGLRENDERBUFFERSTORAGEPROC, glRenderbufferStorage)                                      \
    X(PFNGLSHADERSOURCEPROC, glShaderSource)                                                    \
    X(PFNGLUNIFORM1FPROC, glUniform1f)                                                          \
    X(PFNGLUNIFORM1IPROC, glUniform1i)                                                          \
    X(PFNGLUNIFORM3FVPROC, glUniform3fv)                                                        \
    X(PFNGLUNIFORM4FVPROC, glUniform4fv)                                                        \
    X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv)                                            \
    X(PFNGLUSEPROGRAMPROC, glUseProgram)                                                        \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)

#define BIRDS_GL_DECLARE(type, name) extern type birds_##name;
BIRDS_GL_FUNCTIONS(BIRDS_GL_DECLARE)
#undef BIRDS_GL_DECLARE

// O codigo continua chamando glBindVertexArray(...); o nome aponta para o ponteiro carregado.
#define glActiveTexture birds_glActiveTexture
#define glAttachShader birds_glAttachShader
#define glBindBuffer birds_glBindBuffer
#define glBindFramebuffer birds_glBindFramebuffer
#define glBindRenderbuffer birds_glBindRenderbuffer
#define glBindVertexArray birds_glBindVertexArray
#define glBufferData birds_glBufferData
#define glCompileShader birds_glCompileShader
#define glCreateProgram birds_glCreateProgram
#define glCreateShader birds_glCreateShader
#define glDeleteBuffers birds_glDeleteBuffers
#define glDeleteFramebuffers birds_glDeleteFramebuffers
#define glDeleteProgram birds_glDeleteProgram
#define glDeleteRenderbuffers birds_glDeleteRenderbuffers
#define glDeleteShader birds_glDeleteShader
#define glDeleteVertexArrays birds_glDeleteVertexArrays
#define glDrawArraysInstanced birds_glDrawArraysInstanced
#define glEnableVertexAttribArray birds_glEnableVertexAttribArray
#define glFramebufferRenderbuffer birds_glFramebufferRenderbuffer
#define glFramebufferTexture2D birds_glFramebufferTexture2D
#define glGenBuffers birds_glGenBuffers
#define glGenFramebuffers birds_glGenFramebuffers
#define glGenRenderbuffers birds_glGenRenderbuffers
#define glGenVertexArrays birds_glGenVertexArrays
#define glGetProgramInfoLog birds_glGetProgramInfoLog
#define glGetProgramiv birds_glGetProgramiv
#define glGetShaderInfoLog birds_glGetShaderInfoLog
#define glGetShaderiv birds_glGetShaderiv
#define glGetUniformLocation birds_glGetUniformLocation
#define glLinkProgram birds_glLinkProgram
#define glRenderbufferStorage birds_glRenderbufferStorage
#define glShaderSource birds_glShaderSource
#define glUniform1f birds_glUniform1f
#define glUniform1i birds_glUniform1i
#define glUniform3fv birds_glUniform3fv
#define glUniform4fv birds_glUniform4fv
#define glUniformMatrix4fv birds_glUniformMatrix4fv
#define glUseProgram birds_glUseProgram
#define glVertexAttribPointer birds_glVertexAttribPointer
#else
#define GL_GLEXT_PROTOTYPES
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <SDL_opengl.h>
#endif

// Chame logo depois de criar o contexto. Retorna false se o driver nao oferece OpenGL 3.3.
bool loadGlFunctions();
