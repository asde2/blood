#!/usr/bin/env python3
"""Generate gles/raw.blood: GLES 3.2 + EGL 1.5 constants and FFI services.

Usage:
    python tools/gen_bindings.py [gl.xml] [egl.xml] > raw.blood

Without arguments it downloads the Khronos registry XML files.
"""
import re
import sys
import urllib.request
import xml.etree.ElementTree as ET

GL_XML_URL = "https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/xml/gl.xml"
EGL_XML_URL = "https://raw.githubusercontent.com/KhronosGroup/EGL-Registry/main/api/egl.xml"

GLES_FEATURES = ("GL_ES_VERSION_2_0", "GL_ES_VERSION_3_0",
                 "GL_ES_VERSION_3_1", "GL_ES_VERSION_3_2")
EGL_FEATURES = ("EGL_VERSION_1_0", "EGL_VERSION_1_1", "EGL_VERSION_1_2",
                "EGL_VERSION_1_3", "EGL_VERSION_1_4", "EGL_VERSION_1_5")

BLOOD_KEYWORDS = {
    "if", "else", "match", "for", "while", "loop", "break", "continue",
    "return", "fn", "pub", "priv", "struct", "enum", "impl", "trait", "type",
    "let", "mut", "move", "needs", "fails", "fail", "provide", "defer",
    "errdefer", "test", "namespace", "use", "as", "is", "in", "where",
    "linear", "service", "layer", "bundle", "extern", "target", "repr",
    "derive", "intrinsic", "budget", "overflow", "ptr", "view", "copy",
    "const", "static", "true", "false", "self", "Self", "and", "or", "not",
}


def proto_parts(el):
    name = el.find("name").text.strip()
    out = []
    if el.text:
        out.append(el.text)

    def walk(e):
        for ch in e:
            if ch.tag == "name":
                if ch.tail:
                    out.append(ch.tail)
                continue
            if ch.text:
                out.append(ch.text)
            walk(ch)
            if ch.tail:
                out.append(ch.tail)

    walk(el)
    return re.sub(r"\s+", " ", "".join(out)).strip(), name


def snake(s):
    s = re.sub(r"(?<=[a-z])(?=[A-Z])", "_", s)
    s = re.sub(r"(?<=[A-Z])(?=[A-Z][a-z])", "_", s)
    return s.lower()


def safe_param(name):
    name = name.strip()
    if name in BLOOD_KEYWORDS:
        return name + "_"
    return name


def load_xml(arg, url):
    if arg:
        return ET.parse(arg).getroot()
    with urllib.request.urlopen(url, timeout=60) as r:
        return ET.fromstring(r.read())


def collect(root, api, features):
    cmds = {}
    for c in root.findall("./commands/command"):
        proto = c.find("proto")
        if proto is None:
            continue
        rt, nm = proto_parts(proto)
        ps = []
        for p in c.findall("param"):
            ps.append(proto_parts(p))
        cmds[nm] = (rt, ps)
    active = set()
    for f in root.findall("./feature"):
        if f.get("api") != api or f.get("name") not in features:
            continue
        for req in f.findall("./require"):
            for c in req.findall("command"):
                active.add(c.get("name"))
    return cmds, active


def fmt_const(value):
    if value < 0:
        return f"{value}i32", "i32"
    if value <= 0xFFFFFFFF:
        return f"0x{value:08X}u32", "u32"
    return f"0x{value:016X}u64", "u64"


# --- GL type mapping --------------------------------------------------------

GL_SCALAR = {
    "GLenum": "u32", "GLuint": "u32", "GLbitfield": "u32",
    "GLint": "i32", "GLsizei": "i32",
    "GLfloat": "f32", "GLclampf": "f32",
    "GLboolean": "u8",
    "GLbyte": "i8", "GLubyte": "u8", "GLshort": "i16", "GLushort": "u16",
    "GLintptr": "i64", "GLsizeiptr": "i64",
    "GLint64": "i64", "GLuint64": "u64",
    "GLsync": "u64",
}


def gl_return_type(c):
    c = c.strip()
    if c == "void":
        return "void"
    if c in GL_SCALAR:
        return GL_SCALAR[c]
    if c in ("void *", "const GLubyte *"):
        return "u64"
    raise SystemExit(f"unmapped GL return type: {c!r}")


def gl_array_elem(c):
    c = c.replace("const ", "").replace("*", "").strip()
    if c == "GLchar":
        return "u8"
    if c in GL_SCALAR:
        t = GL_SCALAR[c]
        if t == "u64":
            return "u64"
        return t
    if c == "void":
        return "u8"
    raise SystemExit(f"unmapped GL pointer base: {c!r}")


# per-function overrides: {fn: {param_name: blood_decl_fragment or full replacement}}
GL_PARAM_OVERRIDES = {
    "glVertexAttribPointer": {"pointer": ("offset", "u64", None)},
    "glVertexAttribIPointer": {"pointer": ("offset", "u64", None)},
    "glDrawElements": {"indices": ("indices", "u64", None)},
    "glDrawElementsBaseVertex": {"indices": ("indices", "u64", None)},
    "glDrawElementsInstanced": {"indices": ("indices", "u64", None)},
    "glDrawElementsInstancedBaseVertex": {"indices": ("indices", "u64", None)},
    "glDrawRangeElements": {"indices": ("indices", "u64", None)},
    "glDrawRangeElementsBaseVertex": {"indices": ("indices", "u64", None)},
    "glDrawArraysIndirect": {"indirect": ("indirect", "Option<[u8]>", "@ptr")},
    "glDrawElementsIndirect": {"indirect": ("indirect", "Option<[u8]>", "@ptr")},
    "glObjectPtrLabel": {"ptr": ("ptr", "u64", None)},
    "glGetObjectPtrLabel": {"ptr": ("ptr", "u64", None)},
    "glDebugMessageCallback": {"callback": ("callback", "u64", None)},
    "glDebugMessageControl": {"ids": ("ids", "Option<[u32]>", "@ptr")},
    "glTransformFeedbackVaryings": {"varyings": ("varyings", "Option<[u64]>", "@ptr")},
    "glGetUniformIndices": {"uniformNames": ("uniform_names", "Option<[u64]>", "@ptr")},
    "glGetProgramBinary": {"binary": ("binary", "[u8]", "@ptr mut")},
    "glGetBufferPointerv": {"params": ("params", "[u64]", "@ptr mut")},
    "glGetPointerv": {"params": ("params", "[u64]", "@ptr mut")},
    "glGetVertexAttribPointerv": {"pointer": ("pointer", "[u64]", "@ptr mut")},
}
GL_SKIP = {"glShaderSource"}


def gl_param(fn, ctype, pname):
    ov = GL_PARAM_OVERRIDES.get(fn, {}).get(pname)
    if ov:
        name, typ, attr = ov
        return (f"{attr} " if attr else "") + f"{name}: {typ}"
    c = ctype.strip()
    is_const = c.startswith("const ")
    base = c.replace("const ", "").strip()
    name = safe_param(pname)
    if base in GL_SCALAR and "*" not in base:
        return f"{name}: {GL_SCALAR[base]}"
    if base == "GLDEBUGPROC":
        return f"{name}: u64"
    if base in ("GLchar *const*", "GLchar *const *"):
        return f"@ptr {name}: Option<[u64]>"
    if base == "GLchar *":
        if is_const:
            return f"{name}: std.ffi.CStr"
        return f"@ptr mut {name}: [u8]"
    if base == "void *":
        if is_const:
            return f"@ptr {name}: Option<[u8]>"
        return f"@ptr mut {name}: [u8]"
    if base == "void **":
        return f"@ptr mut {name}: [u64]"
    if "*" in base:
        elem = gl_array_elem(base)
        if is_const:
            return f"@ptr {name}: [{elem}]"
        return f"@ptr mut {name}: [{elem}]"
    raise SystemExit(f"unmapped GL param: {fn} {ctype!r} {pname!r}")


def emit_gl(raw_root):
    cmds, active = collect(raw_root, "gles2", GLES_FEATURES)
    enums = {}
    for e in raw_root.findall("./enums/enum"):
        enums[e.get("name")] = e.get("value")
    const_names = []
    for f in raw_root.findall("./feature"):
        if f.get("api") == "gles2" and f.get("name") in GLES_FEATURES:
            for req in f.findall("./require"):
                for e in req.findall("enum"):
                    const_names.append(e.get("name"))
    const_names = sorted(set(const_names))
    lines = ["// --- GLES 3.2 constants (generated from Khronos gl.xml) ---", ""]
    for n in const_names:
        val = int(enums[n], 0)
        lit, typ = fmt_const(val)
        lines.append(f"pub const {n}: {typ} = {lit}")
    lines.append("")
    lines.append("/// Raw OpenGL ES 2.0 / 3.x entry points (C symbols `gl*`).")
    lines.append("/// Pointers to scalar arrays are taken as `@ptr`/`@ptr mut` slices;")
    lines.append("/// `glDrawElements*` index pointers are byte offsets (`u64`).")
    lines.append("pub extern service Gles {")
    seen = set()
    for fn in sorted(active):
        if fn in GL_SKIP:
            continue
        rt, params = cmds[fn]
        mname = snake(fn[2:])
        if mname in seen:
            raise SystemExit(f"duplicate method {mname} for {fn}")
        seen.add(mname)
        rtype = gl_return_type(rt)
        pstr = ", ".join(gl_param(fn, pt, pn) for pt, pn in params)
        arrow = f" -> {rtype}" if rtype != "void" else ""
        lines.append(f'    pub fn {mname}({pstr}){arrow} = "{fn}";')
    lines.append("}")
    return lines


# --- EGL mapping ------------------------------------------------------------

EGL_SCALAR = {
    "EGLint": "i32", "EGLBoolean": "u32", "EGLenum": "u32",
    "EGLAttrib": "i64", "EGLTime": "u64",
    "EGLDisplay": "u64", "EGLSurface": "u64", "EGLConfig": "u64",
    "EGLContext": "u64", "EGLImage": "u64", "EGLSync": "u64",
    "EGLNativeDisplayType": "u64", "EGLNativeWindowType": "u64",
    "EGLNativePixmapType": "u64", "EGLClientBuffer": "u64",
}


def egl_return_type(c):
    c = c.strip()
    if c in EGL_SCALAR:
        return EGL_SCALAR[c]
    if c in ("const char *", "__eglMustCastToProperFunctionPointerType"):
        return "u64"
    if c == "void *":
        return "u64"
    raise SystemExit(f"unmapped EGL return: {c!r}")


def egl_param(ctype, pname):
    c = ctype.strip()
    name = safe_param(pname)
    is_const = c.startswith("const ")
    base = c.replace("const ", "").strip()
    if base in EGL_SCALAR and "*" not in base:
        return f"{name}: {EGL_SCALAR[base]}"
    if base == "char *":
        return f"{name}: std.ffi.CStr"
    if base == "void *":
        return f"{name}: u64"
    if base == "EGLint *":
        if is_const:
            return f"@ptr {name}: [i32]"
        return f"@ptr mut {name}: [i32]"
    if base == "EGLAttrib *":
        if is_const:
            return f"@ptr {name}: [i64]"
        return f"@ptr mut {name}: [i64]"
    if base == "EGLConfig *":
        return f"@ptr mut {name}: [u64]"
    raise SystemExit(f"unmapped EGL param: {ctype!r} {pname!r}")


def emit_egl(egl_root):
    cmds, active = collect(egl_root, "egl", EGL_FEATURES)
    vals = {}
    for e in egl_root.findall("./enums/enum"):
        vals[e.get("name")] = e.get("value")
    names = []
    for f in egl_root.findall("./feature"):
        if f.get("api") == "egl" and f.get("name") in EGL_FEATURES:
            for req in f.findall("./require"):
                for e in req.findall("enum"):
                    names.append(e.get("name"))
    names = sorted(set(names))
    specials = {
        "EGL_DEFAULT_DISPLAY": ("u64", "0u64"),
        "EGL_NO_DISPLAY": ("u64", "0u64"),
        "EGL_NO_CONTEXT": ("u64", "0u64"),
        "EGL_NO_SURFACE": ("u64", "0u64"),
        "EGL_NO_IMAGE": ("u64", "0u64"),
        "EGL_NO_SYNC": ("u64", "0u64"),
        "EGL_DONT_CARE": ("i32", "-1i32"),
        "EGL_UNKNOWN": ("i32", "-1i32"),
        "EGL_FOREVER": ("u64", "0xFFFFFFFFFFFFFFFFu64"),
    }
    lines = ["// --- EGL 1.5 constants (generated from Khronos egl.xml) ---", ""]
    for n in names:
        if n in specials:
            typ, lit = specials[n]
        else:
            raw = vals[n]
            if not re.fullmatch(r"(0x[0-9A-Fa-f]+|-?\d+)", raw):
                raise SystemExit(f"unmapped EGL constant {n}={raw}")
            v = int(raw, 0)
            typ = "i32"
            lit = f"{v}" if v < 0 else f"0x{v:08X}"
            lit += "i32" if v < 0 else ""
            if v > 0x7FFFFFFF:
                typ = "u32"
                lit = f"0x{v:08X}u32"
        lines.append(f"pub const {n}: {typ} = {lit}")
    lines.append("")
    lines.append("/// Raw EGL 1.5 entry points (C symbols `egl*`, ANGLE).")
    lines.append("pub extern service Egl {")
    for fn in sorted(active):
        rt, params = cmds[fn]
        mname = snake(fn[3:])
        rtype = egl_return_type(rt)
        pstr = ", ".join(egl_param(pt, pn) for pt, pn in params)
        arrow = f" -> {rtype}" if rtype != "void" else ""
        lines.append(f'    pub fn {mname}({pstr}){arrow} = "{fn}";')
    lines.append("}")
    return lines


def main():
    gl_path = sys.argv[1] if len(sys.argv) > 1 else None
    egl_path = sys.argv[2] if len(sys.argv) > 2 else None
    out = [
        "// GENERATED FILE - do not edit by hand.",
        "// Regenerate with: python tools/gen_bindings.py gl.xml egl.xml > raw.blood",
        "// Sources: Khronos OpenGL-Registry gl.xml + EGL-Registry egl.xml.",
        "namespace gles",
        "",
    ]
    out += emit_gl(load_xml(gl_path, GL_XML_URL))
    out.append("")
    out += emit_egl(load_xml(egl_path, EGL_XML_URL))
    out.append("")
    sys.stdout.write("\n".join(out))


if __name__ == "__main__":
    main()
