// Tiny C glue for GLES calls that need pointer-to-pointer or typed pointer
// arguments (shader sources, names, logs, typed buffer/texture uploads).
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef unsigned int GLbitfield;
typedef unsigned char GLboolean;
typedef int GLint;
typedef int GLsizei;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef float GLfloat;
typedef char GLchar;

extern void glShaderSource(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length);
extern void glCompileShader(GLuint shader);
extern void glGetShaderiv(GLuint shader, GLenum pname, GLint* params);
extern void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
extern GLuint glCreateShader(GLenum type);
extern void glDeleteShader(GLuint shader);
extern GLuint glCreateProgram(void);
extern void glAttachShader(GLuint program, GLuint shader);
extern void glBindAttribLocation(GLuint program, GLuint index, const GLchar* name);
extern void glLinkProgram(GLuint program);
extern GLuint glGetError(void);
extern void glGetProgramiv(GLuint program, GLenum pname, GLint* params);
extern void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
extern void glUseProgram(GLuint program);
extern void glDeleteProgram(GLuint program);
extern GLint glGetUniformLocation(GLuint program, const GLchar* name);
extern GLint glGetAttribLocation(GLuint program, const GLchar* name);
extern GLuint glGetUniformBlockIndex(GLuint program, const GLchar* uniformBlockName);
extern void glGetActiveUniform(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type, GLchar* name);
extern void glGetActiveAttrib(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type, GLchar* name);
extern const unsigned char* glGetString(GLenum name);
extern const unsigned char* glGetStringi(GLenum name, GLuint index);
extern void glGetIntegerv(GLenum pname, GLint* data);
extern void glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
extern void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data);
extern void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* pixels);
extern void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* pixels);
extern void glTexImage3D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const void* pixels);
extern void glTexSubImage3D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void* pixels);
extern void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels);

static int32_t call_name_i32(
    const char* name, size_t len,
    int32_t (*fn)(uint32_t, const char*), uint32_t program) {
    if (!name) {
        return -1;
    }
    char stackbuf[512];
    char* buf = stackbuf;
    if (len + 1 > sizeof(stackbuf)) {
        buf = (char*)malloc(len + 1);
        if (!buf) {
            return -1;
        }
    }
    memcpy(buf, name, len);
    buf[len] = '\0';
    int32_t res = fn(program, buf);
    if (buf != stackbuf) {
        free(buf);
    }
    return res;
}

static int32_t uniform_location_impl(uint32_t program, const char* name) {
    return (int32_t)glGetUniformLocation((GLuint)program, name);
}

static int32_t attrib_location_impl(uint32_t program, const char* name) {
    return (int32_t)glGetAttribLocation((GLuint)program, name);
}

int32_t gles_get_uniform_location(uint32_t program, const char* name, size_t len) {
    return call_name_i32(name, len, uniform_location_impl, program);
}

int32_t gles_get_attrib_location(uint32_t program, const char* name, size_t len) {
    return call_name_i32(name, len, attrib_location_impl, program);
}

uint32_t gles_get_uniform_block_index(uint32_t program, const char* name, size_t len) {
    if (!name) {
        return 0xFFFFFFFFu;
    }
    char stackbuf[512];
    char* buf = stackbuf;
    if (len + 1 > sizeof(stackbuf)) {
        buf = (char*)malloc(len + 1);
        if (!buf) {
            return 0xFFFFFFFFu;
        }
    }
    memcpy(buf, name, len);
    buf[len] = '\0';
    uint32_t res = (uint32_t)glGetUniformBlockIndex((GLuint)program, buf);
    if (buf != stackbuf) {
        free(buf);
    }
    return res;
}

void gles_bind_attrib_location(uint32_t program, uint32_t index, const char* name, size_t len) {
    if (!name) {
        return;
    }
    char stackbuf[512];
    char* buf = stackbuf;
    if (len + 1 > sizeof(stackbuf)) {
        buf = (char*)malloc(len + 1);
        if (!buf) {
            return;
        }
    }
    memcpy(buf, name, len);
    buf[len] = '\0';
    glBindAttribLocation((GLuint)program, (GLuint)index, buf);
    if (buf != stackbuf) {
        free(buf);
    }
}

void gles_shader_source(uint32_t shader, const char* src, size_t len) {
    const char* sources[1];
    GLint lengths[1];
    sources[0] = src;
    lengths[0] = (GLint)len;
    glShaderSource((GLuint)shader, 1, sources, lengths);
}

size_t gles_shader_log(uint32_t shader, char* out, size_t cap) {
    if (!out || cap == 0) {
        return 0;
    }
    GLsizei len = 0;
    glGetShaderInfoLog((GLuint)shader, (GLsizei)cap, &len, out);
    if (len < 0) {
        len = 0;
    }
    if ((size_t)len >= cap) {
        len = (GLsizei)(cap - 1);
    }
    out[len] = '\0';
    return (size_t)len;
}

size_t gles_program_log(uint32_t program, char* out, size_t cap) {
    if (!out || cap == 0) {
        return 0;
    }
    GLsizei len = 0;
    glGetProgramInfoLog((GLuint)program, (GLsizei)cap, &len, out);
    if (len < 0) {
        len = 0;
    }
    if ((size_t)len >= cap) {
        len = (GLsizei)(cap - 1);
    }
    out[len] = '\0';
    return (size_t)len;
}

int32_t gles_active_uniform(
    uint32_t program, uint32_t index,
    int32_t* size, uint32_t* type, char* name, size_t cap) {
    if (!name || cap == 0) {
        return -1;
    }
    GLsizei len = 0;
    GLint sz = 0;
    GLenum tp = 0;
    glGetActiveUniform((GLuint)program, (GLuint)index, (GLsizei)cap, &len, &sz, &tp, name);
    if (len < 0) {
        len = 0;
    }
    if ((size_t)len >= cap) {
        len = (GLsizei)(cap - 1);
    }
    name[len] = '\0';
    if (size) {
        *size = (int32_t)sz;
    }
    if (type) {
        *type = (uint32_t)tp;
    }
    return (int32_t)len;
}

int32_t gles_active_attrib(
    uint32_t program, uint32_t index,
    int32_t* size, uint32_t* type, char* name, size_t cap) {
    if (!name || cap == 0) {
        return -1;
    }
    GLsizei len = 0;
    GLint sz = 0;
    GLenum tp = 0;
    glGetActiveAttrib((GLuint)program, (GLuint)index, (GLsizei)cap, &len, &sz, &tp, name);
    if (len < 0) {
        len = 0;
    }
    if ((size_t)len >= cap) {
        len = (GLsizei)(cap - 1);
    }
    name[len] = '\0';
    if (size) {
        *size = (int32_t)sz;
    }
    if (type) {
        *type = (uint32_t)tp;
    }
    return (int32_t)len;
}

// --- Info strings / extensions ---------------------------------------------

size_t gles_info_string(uint32_t name, char* out, size_t cap) {
    if (!out || cap == 0) {
        return 0;
    }
    const char* s = (const char*)glGetString((GLenum)name);
    if (!s) {
        out[0] = '\0';
        return 0;
    }
    size_t len = strlen(s);
    size_t n = len < cap - 1 ? len : cap - 1;
    memcpy(out, s, n);
    out[n] = '\0';
    return n;
}

size_t gles_info_string_i(uint32_t name, uint32_t index, char* out, size_t cap) {
    if (!out || cap == 0) {
        return 0;
    }
    const char* s = (const char*)glGetStringi((GLenum)name, (GLuint)index);
    if (!s) {
        out[0] = '\0';
        return 0;
    }
    size_t len = strlen(s);
    size_t n = len < cap - 1 ? len : cap - 1;
    memcpy(out, s, n);
    out[n] = '\0';
    return n;
}

size_t gles_extension_count(void) {
    GLint count = 0;
    glGetIntegerv(0x821D, &count); // GL_NUM_EXTENSIONS
    if (count < 0) {
        return 0;
    }
    return (size_t)count;
}

uint32_t gles_has_extension(const char* name, size_t len) {
    if (!name || len == 0) {
        return 0;
    }
    GLint count = 0;
    glGetIntegerv(0x821D, &count);
    if (count > 0) {
        for (GLint i = 0; i < count; i++) {
            const char* e = (const char*)glGetStringi(0x1F03, (GLuint)i);
            if (e && strlen(e) == len && memcmp(e, name, len) == 0) {
                return 1;
            }
        }
        return 0;
    }
    const char* all = (const char*)glGetString(0x1F03); // GL_EXTENSIONS
    if (!all) {
        return 0;
    }
    const char* p = all;
    while (*p) {
        while (*p == ' ') {
            p++;
        }
        const char* start = p;
        while (*p && *p != ' ') {
            p++;
        }
        size_t n = (size_t)(p - start);
        if (n == len && memcmp(start, name, len) == 0) {
            return 1;
        }
    }
    return 0;
}

// --- Typed buffer uploads ---------------------------------------------------

void gles_buffer_data_f32(uint32_t target, int64_t size, const float* data, uint32_t usage) {
    glBufferData((GLenum)target, (GLsizeiptr)size, data, (GLenum)usage);
}
void gles_buffer_data_u16(uint32_t target, int64_t size, const uint16_t* data, uint32_t usage) {
    glBufferData((GLenum)target, (GLsizeiptr)size, data, (GLenum)usage);
}
void gles_buffer_data_u32(uint32_t target, int64_t size, const uint32_t* data, uint32_t usage) {
    glBufferData((GLenum)target, (GLsizeiptr)size, data, (GLenum)usage);
}
void gles_buffer_data_i16(uint32_t target, int64_t size, const int16_t* data, uint32_t usage) {
    glBufferData((GLenum)target, (GLsizeiptr)size, data, (GLenum)usage);
}
void gles_buffer_data_i32(uint32_t target, int64_t size, const int32_t* data, uint32_t usage) {
    glBufferData((GLenum)target, (GLsizeiptr)size, data, (GLenum)usage);
}

void gles_buffer_sub_data_f32(uint32_t target, int64_t offset, int64_t size, const float* data) {
    glBufferSubData((GLenum)target, (GLintptr)offset, (GLsizeiptr)size, data);
}
void gles_buffer_sub_data_u16(uint32_t target, int64_t offset, int64_t size, const uint16_t* data) {
    glBufferSubData((GLenum)target, (GLintptr)offset, (GLsizeiptr)size, data);
}
void gles_buffer_sub_data_u32(uint32_t target, int64_t offset, int64_t size, const uint32_t* data) {
    glBufferSubData((GLenum)target, (GLintptr)offset, (GLsizeiptr)size, data);
}
void gles_buffer_sub_data_i16(uint32_t target, int64_t offset, int64_t size, const int16_t* data) {
    glBufferSubData((GLenum)target, (GLintptr)offset, (GLsizeiptr)size, data);
}
void gles_buffer_sub_data_i32(uint32_t target, int64_t offset, int64_t size, const int32_t* data) {
    glBufferSubData((GLenum)target, (GLintptr)offset, (GLsizeiptr)size, data);
}

// --- Typed texture uploads --------------------------------------------------

void gles_tex_image_2d_f32(
    uint32_t target, int32_t level, int32_t internalformat,
    int32_t width, int32_t height, int32_t border,
    uint32_t format, uint32_t type, const float* pixels) {
    glTexImage2D((GLenum)target, (GLint)level, (GLint)internalformat,
                 (GLsizei)width, (GLsizei)height, (GLint)border,
                 (GLenum)format, (GLenum)type, pixels);
}

void gles_tex_sub_image_2d_f32(
    uint32_t target, int32_t level, int32_t xoffset, int32_t yoffset,
    int32_t width, int32_t height, uint32_t format, uint32_t type,
    const float* pixels) {
    glTexSubImage2D((GLenum)target, (GLint)level, (GLint)xoffset, (GLint)yoffset,
                    (GLsizei)width, (GLsizei)height, (GLenum)format, (GLenum)type, pixels);
}

void gles_tex_image_3d_f32(
    uint32_t target, int32_t level, int32_t internalformat,
    int32_t width, int32_t height, int32_t depth, int32_t border,
    uint32_t format, uint32_t type, const float* pixels) {
    glTexImage3D((GLenum)target, (GLint)level, (GLint)internalformat,
                 (GLsizei)width, (GLsizei)height, (GLsizei)depth, (GLint)border,
                 (GLenum)format, (GLenum)type, pixels);
}

void gles_tex_sub_image_3d_f32(
    uint32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset,
    int32_t width, int32_t height, int32_t depth, uint32_t format, uint32_t type,
    const float* pixels) {
    glTexSubImage3D((GLenum)target, (GLint)level, (GLint)xoffset, (GLint)yoffset, (GLint)zoffset,
                    (GLsizei)width, (GLsizei)height, (GLsizei)depth, (GLenum)format, (GLenum)type, pixels);
}

// --- Pixel readback --------------------------------------------------------

void gles_read_pixels_u8(
    int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t format, uint32_t type, uint8_t* pixels) {
    glReadPixels((GLint)x, (GLint)y, (GLsizei)width, (GLsizei)height, (GLenum)format, (GLenum)type, pixels);
}

void gles_read_pixels_f32(
    int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t format, float* pixels) {
    glReadPixels((GLint)x, (GLint)y, (GLsizei)width, (GLsizei)height, (GLenum)format, (GLenum)0x1406 /* GL_FLOAT */, pixels);
}
