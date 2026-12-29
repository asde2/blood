// The page under a game: OpenGL ES becomes WebGL 2, and sound, keys, the mouse, gamepads and files
// come from the browser. The names are those of the C files in `gles`, `sound` and `net`.
"use strict";

let GAME_CODE = "", GAME_FILES = "", GAME_NAME = "";

async function play() {
    const $ = id => document.getElementById(id);
    const canvas = $("view");
    const stop = text => {
        $("word").textContent = text;
        $("bar").style.display = "none";
        $("cover").hidden = false;
        $("pad").hidden = true;
    };
    if (GAME_NAME) document.title = GAME_NAME;
    // The application for Android gives the page what browsers keep from it.
    const phone = window.BloodPhone;
    if (!phone && location.protocol === "https:" && navigator.serviceWorker && window === top) navigator.serviceWorker.register("sw.js").catch(() => {});

    const unpack = async text => {
        const raw = atob(text), bytes = new Uint8Array(raw.length);
        for (let i = 0; i < raw.length; i++) bytes[i] = raw.charCodeAt(i);
        const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream("gzip"));
        return new Uint8Array(await new Response(stream).arrayBuffer());
    };

    // --- Files: name -> bytes. Saves also stay in the browser. ---------------------------------
    const files = new Map();
    const store = "blood " + (GAME_NAME || location.pathname) + " ";
    const lasting = name => name === "save.json" || name === "settings.json" || name.startsWith("saves/");
    const text_of = new TextDecoder(), bytes_of = new TextEncoder();
    const clean = path => path.replace(/^(\.\/)+/, "").replace(/\/+$/, "");

    const read_tar = bytes => {
        let long = "";
        for (let at = 0; at + 512 <= bytes.length;) {
            const head = bytes.subarray(at, at + 512);
            if (head[0] === 0) break;
            const word = (from, n) => text_of.decode(head.subarray(from, from + n)).replace(/\0.*$/s, "");
            const size = parseInt(word(124, 12), 8), kind = String.fromCharCode(head[156]);
            const body = bytes.subarray(at + 512, at + 512 + size);
            if (kind === "L") long = text_of.decode(body).replace(/\0.*$/s, "");
            else {
                files.set(long || word(0, 100), body);
                long = "";
            }
            at += 512 + Math.ceil(size / 512) * 512;
        }
    };
    const keep = name => {
        const bytes = files.get(name);
        try {
            if (lasting(name)) localStorage.setItem(store + name, text_of.decode(bytes));
        } catch { /* A private window keeps nothing. */ }
        if (name.startsWith("screenshots/") && name.endsWith(".png")) {
            const a = document.createElement("a");
            a.href = URL.createObjectURL(new Blob([bytes], { type: "image/png" }));
            a.download = name.slice(12);
            a.click();
            setTimeout(() => URL.revokeObjectURL(a.href), 10000);
        }
    };

    // --- Memory of the program ------------------------------------------------------------------
    let memory, u8 = new Uint8Array(0), i32, f32;
    const fresh = () => {
        if (u8.buffer !== memory.buffer) {
            u8 = new Uint8Array(memory.buffer);
            i32 = new Int32Array(memory.buffer);
            f32 = new Float32Array(memory.buffer);
        }
    };
    const str = (p, n) => { fresh(); return text_of.decode(u8.subarray(p >>> 0, (p >>> 0) + n)); };
    const put_text = (text, p, cap) => {
        fresh();
        const b = bytes_of.encode(text), n = Math.min(b.length, Number(cap) - 1);
        u8.set(b.subarray(0, n), p >>> 0);
        u8[(p >>> 0) + n] = 0;
        return n;
    };
    const set_i = (p, v) => { fresh(); i32[p >>> 2] = v; };
    const set_f = (p, v) => { fresh(); f32[p >>> 2] = v; };

    // --- Picture --------------------------------------------------------------------------------
    const gl = canvas.getContext("webgl2", { alpha: false, antialias: false, depth: true, stencil: false, powerPreference: "high-performance" });
    if (!gl) return stop("Этот браузер не умеет WebGL 2. Обнови его или открой игру в Chrome, Edge, Firefox или Safari 16.4 и новее.");
    for (const x of ["EXT_color_buffer_float", "EXT_color_buffer_half_float", "OES_texture_float_linear", "EXT_float_blend", "EXT_texture_filter_anisotropic"]) gl.getExtension(x);
    canvas.addEventListener("webglcontextlost", () => stop("Браузер забрал видеокарту у игры. Обнови страницу."));
    let ratio = 1, resized = true;
    const fit = () => {
        const d = window.devicePixelRatio || 1;
        // Words are drawn in points, so on very dense screens half of them is enough.
        ratio = d > 1.5 ? d / 2 : d;
        const w = Math.max(Math.round(canvas.clientWidth * ratio), 16), h = Math.max(Math.round(canvas.clientHeight * ratio), 16);
        if (w === canvas.width && h === canvas.height) return;
        canvas.width = w;
        canvas.height = h;
        resized = true;
    };
    fit();
    // Numbers of OpenGL for the objects of WebGL.
    const table = () => [null];
    const buffers = table(), textures = table(), frames = table(), renders = table(), arrays = table(), shaders = table(), programs = table(), places = [], samplers = table();
    const add = (t, x) => { t.push(x); return t.length - 1; };
    const gen = (t, make) => (n, p) => { for (let k = 0; k < n; k++) { const id = add(t, make()); set_i(p + k * 4, id); } };
    const del = (t, drop) => (n, p) => {
        fresh();
        for (let k = 0; k < n; k++) {
            const id = i32[(p >>> 2) + k];
            if (t[id]) drop(t[id]);
            t[id] = null;
        }
    };
    const place = k => k < 0 ? null : places[k];
    const pixels = (p, w, h, format, type) => {
        if (!p) return null;
        fresh();
        const parts = { 0x1903: 1, 0x8227: 2, 0x1907: 3, 0x1908: 4, 0x1902: 1, 0x1909: 1, 0x190A: 2, 0x1906: 1, 0x8D94: 1, 0x8228: 2, 0x8D99: 4 }[format] || 4;
        if (type === 0x1406) return new Float32Array(memory.buffer, p >>> 0, w * h * parts);
        if (type === 0x140B || type === 0x1403) return new Uint16Array(memory.buffer, p >>> 0, w * h * parts);
        if (type === 0x1405) return new Uint32Array(memory.buffer, p >>> 0, w * h * parts);
        return new Uint8Array(memory.buffer, p >>> 0, w * h * parts);
    };
    const data = (target, size, p, usage) => {
        const n = Number(size);
        fresh();
        if (p && n) gl.bufferData(target, u8.subarray(p >>> 0, (p >>> 0) + n), usage); else gl.bufferData(target, n, usage);
    };
    const env = {
        glActiveTexture: t => gl.activeTexture(t),
        glAttachShader: (p, s) => gl.attachShader(programs[p], shaders[s]),
        glBindBuffer: (t, b) => gl.bindBuffer(t, buffers[b]),
        glBindFramebuffer: (t, f) => gl.bindFramebuffer(t, frames[f]),
        glBindRenderbuffer: (t, r) => gl.bindRenderbuffer(t, renders[r]),
        glBindTexture: (t, x) => gl.bindTexture(t, textures[x]),
        glBindVertexArray: a => gl.bindVertexArray(arrays[a]),
        glBlendFunc: (a, b) => gl.blendFunc(a, b),
        glBlitFramebuffer: (...a) => gl.blitFramebuffer(...a),
        glCheckFramebufferStatus: t => gl.checkFramebufferStatus(t),
        glClear: m => gl.clear(m),
        glClearColor: (r, g, b, a) => gl.clearColor(r, g, b, a),
        glCompileShader: s => gl.compileShader(shaders[s]),
        glCreateProgram: () => add(programs, gl.createProgram()),
        glCreateShader: t => add(shaders, gl.createShader(t)),
        glDeleteProgram: p => gl.deleteProgram(programs[p]),
        glDeleteShader: s => gl.deleteShader(shaders[s]),
        glDeleteBuffers: del(buffers, x => gl.deleteBuffer(x)),
        glDeleteFramebuffers: del(frames, x => gl.deleteFramebuffer(x)),
        glDeleteRenderbuffers: del(renders, x => gl.deleteRenderbuffer(x)),
        glDeleteTextures: del(textures, x => gl.deleteTexture(x)),
        glDeleteVertexArrays: del(arrays, x => gl.deleteVertexArray(x)),
        glGenBuffers: gen(buffers, () => gl.createBuffer()),
        glGenFramebuffers: gen(frames, () => gl.createFramebuffer()),
        glGenRenderbuffers: gen(renders, () => gl.createRenderbuffer()),
        glGenTextures: gen(textures, () => gl.createTexture()),
        glGenSamplers: gen(samplers, () => gl.createSampler()),
        glBindSampler: (unit, x) => gl.bindSampler(unit, samplers[x]),
        glSamplerParameteri: (x, name, v) => gl.samplerParameteri(samplers[x], name, v),
        glGenVertexArrays: gen(arrays, () => gl.createVertexArray()),
        glDepthFunc: f => gl.depthFunc(f),
        glDepthMask: on => gl.depthMask(!!on),
        glDisable: x => gl.disable(x),
        glEnable: x => gl.enable(x),
        glDrawArrays: (m, a, n) => gl.drawArrays(m, a, n),
        glDrawElementsInstanced: (m, n, t, at, count) => gl.drawElementsInstanced(m, n, t, Number(at), count),
        glDrawBuffers: (n, p) => {
            fresh();
            const list = Array.from(i32.subarray(p >>> 2, (p >>> 2) + n), x => x >>> 0);
            gl.drawBuffers(list);
        },
        glEnableVertexAttribArray: k => gl.enableVertexAttribArray(k),
        glVertexAttribPointer: (k, n, t, norm, step, at) => gl.vertexAttribPointer(k, n, t, !!norm, step, Number(at)),
        glVertexAttribDivisor: (k, n) => gl.vertexAttribDivisor(k, n),
        glFramebufferRenderbuffer: (t, a, rt, r) => gl.framebufferRenderbuffer(t, a, rt, renders[r]),
        glFramebufferTexture2D: (t, a, tt, x, level) => gl.framebufferTexture2D(t, a, tt, textures[x], level),
        glGenerateMipmap: t => gl.generateMipmap(t),
        glGetError: () => 0,
        glGetIntegerv: (name, p) => {
            const v = name === 0x821B ? 3 : name === 0x821C ? 0 : gl.getParameter(name);
            set_i(p, typeof v === "number" ? v : v === true ? 1 : 0);
        },
        glGetProgramiv: (x, name, p) => {
            const v = name === 0x8B84 ? (gl.getProgramInfoLog(programs[x]) || "").length + 1 : gl.getProgramParameter(programs[x], name);
            set_i(p, Number(v));
        },
        glGetShaderiv: (x, name, p) => {
            const v = name === 0x8B84 ? (gl.getShaderInfoLog(shaders[x]) || "").length + 1 : gl.getShaderParameter(shaders[x], name);
            set_i(p, Number(v));
        },
        glLinkProgram: p => gl.linkProgram(programs[p]),
        glRenderbufferStorageMultisample: (...a) => gl.renderbufferStorageMultisample(...a),
        glTexImage2D: (t, level, inner, w, h, border, format, type, p) => gl.texImage2D(t, level, inner, w, h, border, format, type, pixels(p, w, h, format, type)),
        gles_tex_image_2d_f32: (t, level, inner, w, h, border, format, type, p) => gl.texImage2D(t, level, inner, w, h, border, format, type, pixels(p, w, h, format, type)),
        glTexParameteri: (t, name, v) => gl.texParameteri(t, name, v),
        glTexStorage2D: (...a) => gl.texStorage2D(...a),
        glUniform1f: (k, a) => gl.uniform1f(place(k), a),
        glUniform1i: (k, a) => gl.uniform1i(place(k), a),
        glUniform2f: (k, a, b) => gl.uniform2f(place(k), a, b),
        glUniform3f: (k, a, b, c) => gl.uniform3f(place(k), a, b, c),
        glUniform4f: (k, a, b, c, d) => gl.uniform4f(place(k), a, b, c, d),
        glUniform4fv: (k, n, p) => { fresh(); gl.uniform4fv(place(k), f32, p >>> 2, n * 4); },
        glUniformMatrix4fv: (k, n, turn, p) => { fresh(); gl.uniformMatrix4fv(place(k), !!turn, f32, p >>> 2, n * 16); },
        glUseProgram: p => gl.useProgram(programs[p]),
        glViewport: (x, y, w, h) => gl.viewport(x, y, w, h),
        gles_buffer_data_f32: data,
        gles_buffer_data_u32: data,
        gles_buffer_data_u16: data,
        gles_shader_source: (s, p, n) => gl.shaderSource(shaders[s], str(p, n)),
        gles_shader_log: (s, p, cap) => BigInt(put_text(gl.getShaderInfoLog(shaders[s]) || "", p, cap)),
        gles_program_log: (s, p, cap) => BigInt(put_text(gl.getProgramInfoLog(programs[s]) || "", p, cap)),
        gles_get_uniform_location: (x, p, n) => {
            const at = gl.getUniformLocation(programs[x], str(p, n));
            if (!at) return -1;
            places.push(at);
            return places.length - 1;
        },
        gles_info_string: (name, p, cap) => {
            const x = name === 0x1F01 && gl.getExtension("WEBGL_debug_renderer_info");
            return BigInt(put_text(String((x && gl.getParameter(x.UNMASKED_RENDERER_WEBGL)) || gl.getParameter(name) || ""), p, cap));
        },
        gles_has_extension: (p, n) => {
            const name = str(p, n).replace(/^GL_/, "");
            return gl.getSupportedExtensions().includes(name) ? 1 : 0;
        },
        gles_read_pixels_u8: (x, y, w, h, format, type, p) => { fresh(); gl.readPixels(x, y, w, h, format, type, u8, p >>> 0); },
        // DLSS and FSR 4 are only for Windows.
        gles_up_start: () => 0,
        gles_up_run: () => 0,
        gles_up_stop: () => {},
        gles_up_close: () => {},
        gles_up_note: (p, cap) => put_text("DLSS и FSR 4 есть только в Windows", p, cap),
    };

    // --- EGL: the canvas already has everything -------------------------------------------------
    Object.assign(env, {
        eglGetDisplay: () => 1n,
        eglGetPlatformDisplay: () => 1n,
        eglInitialize: (d, a, b) => { set_i(a, 1); set_i(b, 5); return 1; },
        eglBindAPI: () => 1,
        eglChooseConfig: (d, a, out, cap, n) => {
            if (out) { set_i(out, 1); set_i(out + 4, 0); }
            set_i(n, 1);
            return 1;
        },
        eglGetConfigAttrib: (d, c, name, p) => { set_i(p, 0); return 1; },
        eglCreateContext: () => 1n,
        eglCreateWindowSurface: () => 1n,
        eglMakeCurrent: () => 1,
        eglGetError: () => 0x3000,
        eglSwapInterval: () => 1,
        eglDestroyContext: () => 1,
        eglDestroySurface: () => 1,
        eglTerminate: () => 1,
        gles_native_display: () => 1n,
        gles_native_visual: () => 0,
        gles_bring_vulkan: () => 0,
        gles_fast_adapter: () => 0,
    });

    // --- Keys, the mouse, touches ---------------------------------------------------------------
    const down = new Uint8Array(256), tapped = new Uint8Array(256);
    const mouse = { x: 0, y: 0, held: [0, 0, 0], tap: [0, 0, 0], wheel: 0, dx: 0, dy: 0 };
    const typed = [];
    const codes = {
        Enter: 13, NumpadEnter: 13, Escape: 27, Space: 32, Tab: 9, Backspace: 8, ShiftLeft: 160, ShiftRight: 161, ControlLeft: 162, ControlRight: 163, AltLeft: 164, AltRight: 165,
        ArrowLeft: 37, ArrowUp: 38, ArrowRight: 39, ArrowDown: 40, PageUp: 33, PageDown: 34, End: 35, Home: 36, Insert: 45, Delete: 46, CapsLock: 20, Pause: 19,
        Semicolon: 186, Equal: 187, Comma: 188, Minus: 189, Period: 190, Slash: 191, Backquote: 192, BracketLeft: 219, Backslash: 220, BracketRight: 221, Quote: 222,
        NumpadMultiply: 106, NumpadAdd: 107, NumpadSubtract: 109, NumpadDecimal: 110, NumpadDivide: 111,
    };
    const number = code => codes[code] || (/^Key[A-Z]$/.test(code) ? code.charCodeAt(3) : /^Digit\d$/.test(code) ? code.charCodeAt(5) : /^Numpad\d$/.test(code) ? 96 + +code[6] : /^F\d+$/.test(code) ? 111 + +code.slice(1) : 0);
    const press = (k, on) => {
        if (!k || k > 255) return;
        down[k] = on;
        if (on) tapped[k] = 1;
        if (k >= 160 && k <= 165) {
            const one = 16 + ((k - 160) >> 1);
            down[one] = down[k] | down[k ^ 1];
            if (on) tapped[one] = 1;
        }
    };
    let jump = false, caught = false, focused = true, full = null, loose = false;
    const release = () => { down.fill(0); mouse.held.fill(0); };
    const catch_mouse = () => {
        if (!caught || touching || document.pointerLockElement === canvas) return;
        const p = canvas.requestPointerLock({ unadjustedMovement: true });
        if (p && p.catch) p.catch(e => {
            if (e.name !== "NotSupportedError") return;
            const q = canvas.requestPointerLock();
            if (q && q.catch) q.catch(() => {});
        });
    };
    const go_full = () => {
        if (full === null || full === !!document.fullscreenElement) { full = null; return; }
        const p = full ? document.documentElement.requestFullscreen?.() : document.exitFullscreen?.();
        if (p) p.then(() => { full = null; }, () => {});
    };
    addEventListener("keydown", e => {
        if (e.metaKey || (e.ctrlKey && /^Key[RTWNL]$/.test(e.code)) || e.code === "F5" || e.code === "F12") return;
        press(number(e.code), 1);
        if (e.key.length === 1 && !e.ctrlKey) for (let k = 0; k < e.key.length; k++) typed.push(e.key.charCodeAt(k));
        else if (e.key === "Backspace") typed.push(8);
        else if (e.key === "Enter") typed.push(13);
        else if (e.key === "Escape") typed.push(27);
        wake();
        go_full();
        e.preventDefault();
    });
    addEventListener("keyup", e => press(number(e.code), 0));
    addEventListener("blur", () => { focused = false; release(); });
    addEventListener("focus", () => { focused = true; });
    document.addEventListener("visibilitychange", () => { focused = !document.hidden; if (!focused) release(); if (audio) if (focused) audio.resume(); else audio.suspend(); });
    document.addEventListener("pointerlockchange", () => {
        jump = document.pointerLockElement === canvas;
        // The browser keeps this Escape for itself, but games open menus with it.
        if (document.pointerLockElement !== canvas && caught && focused) tapped[27] = 1;
    });
    // Where the mouse cannot be held, it still turns the view while it moves over the game.
    document.addEventListener("pointerlockerror", () => { loose = true; });
    const buttons = [0, 2, 1];
    canvas.addEventListener("mousedown", e => {
        if (touching) return;
        canvas.focus();
        wake();
        catch_mouse();
        const k = buttons[e.button];
        if (k !== undefined) mouse.held[k] = mouse.tap[k] = 1;
        e.preventDefault();
    });
    addEventListener("mouseup", e => {
        const k = buttons[e.button];
        if (k !== undefined) mouse.held[k] = 0;
        go_full();
    });
    addEventListener("mousemove", e => {
        if (touching) return;
        if (document.pointerLockElement === canvas) {
            // Some browsers begin with a jump to the middle of the window.
            if (jump) { jump = false; return; }
            loose = false;
            mouse.dx += e.movementX;
            mouse.dy += e.movementY;
        } else {
            if (loose && caught) {
                mouse.dx += e.movementX;
                mouse.dy += e.movementY;
            }
            mouse.x = e.clientX * ratio;
            mouse.y = e.clientY * ratio;
        }
    });
    canvas.addEventListener("wheel", e => { mouse.wheel -= Math.sign(e.deltaY); e.preventDefault(); }, { passive: false });
    canvas.addEventListener("contextmenu", e => e.preventDefault());

    // On a phone: a stick and buttons on the screen, a finger elsewhere turns the view or presses.
    let touching = false;
    const touch = { on: false, x: 0, y: 0, buttons: 0 };
    const pad_shown = () => {
        if (touching) return;
        touching = true;
        touch.on = true;
        $("pad").hidden = false;
    };
    const fingers = new Map();
    canvas.addEventListener("pointerdown", e => {
        if (e.pointerType !== "touch") return;
        pad_shown();
        wake();
        go_full();
        fingers.set(e.pointerId, { x: e.clientX, y: e.clientY, far: 0 });
        mouse.x = e.clientX * ratio;
        mouse.y = e.clientY * ratio;
        if (!caught) mouse.held[0] = mouse.tap[0] = 1;
    });
    canvas.addEventListener("pointermove", e => {
        const f = fingers.get(e.pointerId);
        if (!f) return;
        if (caught) {
            mouse.dx += (e.clientX - f.x) * 2;
            mouse.dy += (e.clientY - f.y) * 2;
        } else {
            mouse.x = e.clientX * ratio;
            mouse.y = e.clientY * ratio;
        }
        f.far += Math.abs(e.clientX - f.x) + Math.abs(e.clientY - f.y);
        f.x = e.clientX;
        f.y = e.clientY;
    });
    const lift = e => {
        const f = fingers.get(e.pointerId);
        if (!f) return;
        fingers.delete(e.pointerId);
        mouse.held[0] = 0;
        if (caught && f.far < 10) mouse.tap[0] = 1;
    };
    canvas.addEventListener("pointerup", lift);
    canvas.addEventListener("pointercancel", lift);
    const ring = $("ring"), knob = $("knob");
    const lean = e => {
        const r = ring.getBoundingClientRect(), half = r.width / 2;
        let x = (e.clientX - r.left - half) / half, y = (e.clientY - r.top - half) / half;
        const n = Math.max(Math.hypot(x, y), 1);
        x /= n;
        y /= n;
        touch.x = x;
        touch.y = -y;
        knob.style.transform = `translate(${x * 36}px, ${y * 36}px)`;
    };
    ring.addEventListener("pointerdown", e => { ring.setPointerCapture(e.pointerId); wake(); lean(e); });
    ring.addEventListener("pointermove", e => { if (ring.hasPointerCapture(e.pointerId)) lean(e); });
    const rest = () => { touch.x = touch.y = 0; knob.style.transform = ""; };
    ring.addEventListener("pointerup", rest);
    ring.addEventListener("pointercancel", rest);
    for (const b of document.querySelectorAll("#pad button")) {
        const bit = +b.dataset.bit;
        const set = on => e => {
            touch.buttons = on ? touch.buttons | bit : touch.buttons & ~bit;
            b.classList.toggle("down", on);
            wake();
            e.preventDefault();
        };
        b.addEventListener("pointerdown", set(true));
        b.addEventListener("pointerup", set(false));
        b.addEventListener("pointercancel", set(false));
        b.addEventListener("pointerleave", set(false));
    }

    // Fields of a game are drawn by the game, so phones get a hidden one to show their keyboard for.
    const field = $("field"), blank = " ".repeat(30);
    let writing = false, before = "";
    const write = () => {
        if (!writing || !touching) return;
        field.value = before = blank;
        field.focus();
        field.setSelectionRange(blank.length, blank.length);
        if (phone) phone.keyboard();
    };
    field.addEventListener("input", () => {
        const now = field.value;
        let same = 0;
        while (same < now.length && same < before.length && now[same] === before[same]) same++;
        for (let k = same; k < before.length; k++) typed.push(8);
        for (let k = same; k < now.length; k++) typed.push(now[k] === "\n" ? 13 : now.charCodeAt(k));
        before = now;
        if (now.length < 5) field.value = before = blank;
    });
    // Some phones open the keyboard only right under the finger.
    canvas.addEventListener("click", () => { if (document.activeElement !== field) write(); });
    window.phone_back = () => { if (writing) { typed.push(27); return; } tapped[27] = 1; };

    // --- Gamepads -------------------------------------------------------------------------------
    const bits = [0x1000, 0x2000, 0x4000, 0x8000, 0x100, 0x200, 0, 0, 0x20, 0x10, 0x40, 0x80, 1, 2, 4, 8];
    const dead = v => { const a = Math.abs(v); return a < 0.2 ? 0 : Math.sign(v) * Math.min((a - 0.2) / 0.8, 1); };
    const pad_list = () => Array.from(navigator.getGamepads ? navigator.getGamepads() : []).filter(Boolean);
    const tell_pad = (g, b, lx, ly, rx, ry, lt, rt, finger) => {
        let held = 0;
        const v = [0, 0, 0, 0, 0, 0];
        if (g) {
            g.buttons.forEach((x, k) => { if (x.pressed) held |= bits[k] || 0; });
            v[0] = dead(g.axes[0] || 0); v[1] = -dead(g.axes[1] || 0); v[2] = dead(g.axes[2] || 0); v[3] = -dead(g.axes[3] || 0);
            v[4] = g.buttons[6] ? g.buttons[6].value : 0; v[5] = g.buttons[7] ? g.buttons[7].value : 0;
        }
        if (finger && touch.on) {
            held |= touch.buttons;
            if (touch.x || touch.y) { v[0] = touch.x; v[1] = touch.y; }
        }
        set_i(b, held);
        [lx, ly, rx, ry, lt, rt].forEach((p, k) => set_f(p, v[k]));
        return g || (finger && touch.on) ? 1 : 0;
    };

    const W = f => (h, ...a) => f(...a);
    Object.assign(env, {
        gles_window_create: () => 1n,
        gles_window_hwnd: () => 1n,
        gles_window_width: () => canvas.width,
        gles_window_height: () => canvas.height,
        gles_window_poll: () => { fit(); return 1; },
        gles_window_request_close: () => {},
        gles_window_take_resized: () => { const r = resized; resized = false; return r ? 1 : 0; },
        gles_window_focused: () => focused ? 1 : 0,
        gles_window_minimized: () => 0,
        gles_window_key_down: W(k => {
            if (k < 0 || k > 255) return 0;
            const r = down[k] | tapped[k];
            tapped[k] = 0;
            return r;
        }),
        gles_window_mouse_x: () => Math.round(mouse.x),
        gles_window_mouse_y: () => Math.round(mouse.y),
        gles_window_mouse_down: W(k => {
            if (k < 0 || k > 2) return 0;
            return mouse.held[k] | mouse.tap[k];
        }),
        gles_window_take_wheel: () => { const n = mouse.wheel; mouse.wheel = 0; return n; },
        gles_window_take_char: () => typed.shift() || 0,
        gles_window_refresh_rate: () => 0,
        gles_window_fullscreen: W(on => { full = !!on; }),
        gles_window_center: () => {},
        gles_window_resize: () => {},
        gles_window_icon: () => {},
        gles_window_set_title: W((p, n) => { document.title = str(p, n); }),
        gles_window_destroy: () => {},
        gles_window_accept_files: () => {},
        gles_window_take_file: () => 0n,
        gles_window_capture_mouse: W(on => {
            if (caught === !!on) return;
            caught = !!on;
            mouse.dx = mouse.dy = 0;
            if (caught) catch_mouse(); else if (document.pointerLockElement === canvas) document.exitPointerLock();
        }),
        gles_window_mouse_delta: W((x, y) => {
            const a = Math.trunc(mouse.dx), b = Math.trunc(mouse.dy);
            mouse.dx -= a;
            mouse.dy -= b;
            set_i(x, a);
            set_i(y, b);
        }),
        gles_drop_console: () => {},
        gles_complain: (a, n, p, m) => stop(str(p, m)),
        gles_rest: () => {},
        gles_on_deck: () => 0,
        gles_open_link: (at, len) => {
            const link = str(at, len);
            if (phone) phone.link(link); else if (/^https?:/.test(link)) open(link, "_blank", "noopener");
            return 1;
        },
        gles_keyboard: on => {
            writing = !!on;
            if (writing) write(); else { field.blur(); canvas.focus(); }
        },
        gles_user_language: (out, cap) => {
            return BigInt(put_text(navigator.language || "", out, cap));
        },
        gles_local_clock: () => BigInt(Math.floor(Date.now() / 1000) - new Date().getTimezoneOffset() * 60),
        gles_pad_state: (...a) => tell_pad(pad_list()[0], ...a, true),
        gles_pad_at: (k, ...a) => tell_pad(pad_list()[k], ...a, false),
        gles_pad_buzz: power => {
            if (phone && touch.on && !pad_list().length && power !== env.last_buzz) phone.buzz(power > 0 ? 3000 : 0);
            if (power === env.last_buzz) return;
            env.last_buzz = power;
            for (const g of pad_list()) if (g.vibrationActuator && g.vibrationActuator.playEffect)
                g.vibrationActuator.playEffect("dual-rumble", { duration: power > 0 ? 3000 : 0, strongMagnitude: Math.min(power, 1), weakMagnitude: Math.min(power, 1) * 0.8 }).catch(() => {});
        },
    });

    // --- Sound ----------------------------------------------------------------------------------
    let audio = null;
    const samples = [], voices = [];
    // All voices go through one place: the room around them and how dull it is.
    let room = null, decoded = null;
    // Packed sounds are read by the browser before the game begins, because it takes its time for that.
    const unpacked = new Map();
    const sound_key = b => b.length + ":" + Array.from(b.subarray(0, 200)).join() + Array.from(b.subarray(b.length >> 1, (b.length >> 1) + 60)).join();
    const unpack_sounds = async () => {
        const O = window.OfflineAudioContext || window.webkitOfflineAudioContext;
        if (!O) return;
        for (const [name, b] of files) {
            if (!/\.(ogg|mp3)$/i.test(name)) continue;
            // Safari knows only the old way to call this.
            try { unpacked.set(sound_key(b), await new Promise((good, bad) => { const p = new O(2, 1, 44100).decodeAudioData(b.slice().buffer, good, bad); if (p) p.catch(bad); })); } catch { /* This one stays silent. */ }
        }
    };
    const space = () => {
        if (room) return room.dull;
        const dull = audio.createBiquadFilter(), walls = audio.createConvolver(), wet = audio.createGain();
        dull.type = "lowpass";
        dull.frequency.value = 20000;
        wet.gain.value = 0;
        dull.connect(audio.destination);
        dull.connect(walls).connect(wet).connect(audio.destination);
        room = { dull, walls, wet, key: -1 };
        return dull;
    };
    // Browsers let a page sound only after the player has touched it.
    let news = null, mail = [];
    const wake = () => { if (audio && audio.state === "suspended") audio.resume(); };
    Object.assign(env, {
        bsound_open: () => {
            const A = window.AudioContext || window.webkitAudioContext;
            if (!A) return 0;
            try { audio = new A(); } catch { return 0; }
            return 1;
        },
        bsound_load: (p, n, channels, rate) => {
            fresh();
            const from = new Int16Array(memory.buffer, p >>> 0, n), frames_ = Math.floor(n / channels);
            const b = audio.createBuffer(channels, Math.max(frames_, 1), Math.min(Math.max(rate, 8000), 96000));
            for (let c = 0; c < channels; c++) {
                const to = b.getChannelData(c);
                for (let k = 0; k < frames_; k++) to[k] = from[k * channels + c] / 32768;
            }
            return samples.push({ b, slow: rate / b.sampleRate }) - 1;
        },
        bsound_play: (k, volume, again) => {
            const s = samples[k];
            if (!s) return -1;
            let v = 0;
            while (v < 32 && voices[v]) v++;
            if (v === 32) return -1;
            // A sound asked for before the first touch would come much too late.
            if (audio.state !== "running" && !again) return -1;
            const src = audio.createBufferSource(), gain = audio.createGain();
            src.buffer = s.b;
            src.loop = !!again;
            src.playbackRate.value = s.slow;
            gain.gain.value = volume;
            const low = audio.createBiquadFilter(), pan = audio.createStereoPanner ? audio.createStereoPanner() : null;
            low.type = "lowpass";
            low.frequency.value = 20000;
            src.connect(low).connect(gain);
            if (pan) gain.connect(pan).connect(space()); else gain.connect(space());
            const voice = voices[v] = { src, gain, low, pan, slow: s.slow };
            src.onended = () => { if (voices[v] === voice) voices[v] = null; };
            src.start();
            return v;
        },
        bsound_volume: (v, x) => { if (voices[v]) voices[v].gain.gain.value = x; },
        bsound_pitch: (v, x) => { if (voices[v] && x >= 0.05 && x <= 16) voices[v].src.playbackRate.value = voices[v].slow * x; },
        bsound_stop: v => {
            if (!voices[v]) return;
            voices[v].src.stop();
            voices[v] = null;
        },
        bsound_close: () => { if (audio) audio.close(); },
        bsound_pan: (v, pan, low) => {
            if (!voices[v]) return;
            if (voices[v].pan) voices[v].pan.pan.value = pan;
            voices[v].low.frequency.value = Math.min(300 + 20000 * low * low, 20000);
        },
        bsound_space: (wet, size, soft, clear) => {
            if (!audio) return;
            space();
            room.wet.gain.value = wet;
            room.dull.frequency.value = Math.min(120 + 22000 * clear, 20000);
            // A burst of noise that dies away stands for the walls.
            const key = wet > 0 ? Math.round(size * 20) : -1;
            if (key < 0 || key === room.key) return;
            room.key = key;
            const long = Math.floor(audio.sampleRate * (0.5 + size * size * 3)), b = audio.createBuffer(2, long, audio.sampleRate);
            for (let c = 0; c < 2; c++) {
                const to = b.getChannelData(c);
                for (let k = 0, kept = 0; k < long; k++) {
                    kept += (Math.random() * 2 - 1 - kept) * (1 - soft * 0.8);
                    to[k] = kept * Math.pow(1 - k / long, 3);
                }
            }
            room.walls.buffer = b;
        },
        bsound_decode: (p, n) => {
            fresh();
            const b = u8.subarray(p >>> 0, (p >>> 0) + n), k = sound_key(b);
            decoded = unpacked.get(k) || null;
            return BigInt(decoded ? decoded.length * Math.min(decoded.numberOfChannels, 2) : 0);
        },
        bsound_decoded_channels: () => decoded ? Math.min(decoded.numberOfChannels, 2) : 0,
        bsound_decoded_rate: () => decoded ? decoded.sampleRate : 0,
        bsound_decoded: (p, n) => {
            fresh();
            const to = new Int16Array(memory.buffer, p >>> 0, n), channels = Math.min(decoded.numberOfChannels, 2);
            for (let c = 0; c < channels; c++) {
                const from = decoded.getChannelData(c);
                for (let k = 0; k < from.length; k++) to[k * channels + c] = Math.max(-32768, Math.min(32767, from[k] * 32767));
            }
        },
        // Pages may not open plain connections, so in a browser games over the network stay offline.
        bnet_host: port => phone ? phone.host(port) : -2,
        bnet_join: (p, n, port) => phone ? phone.join(str(p, n), port) : -2,
        bnet_look: port => { if (phone) phone.look(port); },
        bnet_title: (p, n) => { if (phone) phone.title(str(p, n)); },
        bnet_poll: (from, len) => {
            if (!phone) return 0;
            if (!news) {
                if (!mail.length) {
                    const all = phone.poll();
                    if (!all) return 0;
                    mail = all.split("\n").reverse();
                }
                const [kind, who, data] = mail.pop().split(" ");
                news = { kind: +kind, who: +who, data: Uint8Array.from(atob(data), c => c.charCodeAt(0)) };
            }
            set_i(from, news.who);
            set_i(len, news.data.length);
            return news.kind;
        },
        bnet_take: (out, cap) => {
            fresh();
            if (news && news.data.length <= Number(cap)) u8.set(news.data, out >>> 0);
            news = null;
        },
        bnet_send: (to, p, n) => {
            if (!phone) return -1;
            const b = copy(p, Number(n));
            let text = "";
            for (let k = 0; k < b.length; k += 8192) text += String.fromCharCode.apply(null, b.subarray(k, k + 8192));
            return phone.send(to, btoa(text));
        },
        // A phone has one way for everything.
        bnet_door: () => 0,
        bnet_knock: () => {},
        bnet_send_fast: (to, p, n) => {
            if (!phone) return -1;
            const b = copy(p, Number(n));
            let text = "";
            for (const x of b) text += String.fromCharCode(x);
            return phone.send(to, btoa(text));
        },
        bnet_kick: to => { if (phone) phone.kick(to); },
        bnet_close: () => { news = null; mail = []; if (phone) phone.close(); },
        bnet_address: (out, cap) => phone ? put_text(phone.address(), out, cap) : 0,
        bnet_day_clock: () => { const d = new Date(); return d.getHours() * 3600 + d.getMinutes() * 60 + d.getSeconds(); },
        bnet_console_open: () => {},
        bnet_console_line: () => -1,
    });

    // --- Files and time for the program -----------------------------------------------------------
    let program, stack = 0;
    const open_files = new Map();
    let next_file = 3;
    const join = (a, b) => { const c = new Uint8Array(a.length + b.length); c.set(a); c.set(b, a.length); return c; };
    const copy = (p, n) => { fresh(); return u8.slice(p >>> 0, (p >>> 0) + n); };
    const folder = dir => { const start = dir === "" || dir === "." ? "" : dir + "/"; for (const k of files.keys()) if (k.startsWith(start)) return true; return false; };
    let listed = "", entries = [];
    Object.assign(env, {
        page_now: () => performance.now(),
        page_wall: () => Date.now(),
        page_size: (p, n) => { const f = clean(str(p, n)), b = files.get(f); return b ? b.length : folder(f) ? -2 : -1; },
        page_read: (p, n, out) => { const b = files.get(clean(str(p, n))); fresh(); u8.set(b, out >>> 0); },
        page_write: (p, n, q, m) => { const f = clean(str(p, n)); files.set(f, copy(q, m)); keep(f); return 1; },
        page_entry: (p, n, k, out, cap) => {
            const dir = clean(str(p, n));
            if (k === 0 || dir !== listed) {
                const start = dir === "" || dir === "." ? "" : dir + "/", names = new Set();
                for (const f of files.keys()) if (f.startsWith(start)) {
                    const rest_ = f.slice(start.length), cut = rest_.indexOf("/");
                    names.add(cut < 0 ? rest_ : "/" + rest_.slice(0, cut));
                }
                entries = [...names].sort();
                listed = dir;
            }
            return k < entries.length ? put_text(entries[k], out, cap) : 0;
        },
        page_remove: (p, n) => {
            const f = clean(str(p, n));
            let some = files.delete(f);
            try { if (lasting(f)) localStorage.removeItem(store + f); } catch { /* A private window. */ }
            for (const k of [...files.keys()]) if (k.startsWith(f + "/")) { files.delete(k); some = true; }
            return some ? 1 : 0;
        },
        page_rename: (p, n, q, m) => {
            const a = clean(str(p, n)), b = clean(str(q, m));
            if (!files.has(a)) return 0;
            files.set(b, files.get(a));
            files.delete(a);
            keep(b);
            return 1;
        },
        page_open: (p, n) => { const f = clean(str(p, n)); files.set(f, new Uint8Array(0)); open_files.set(next_file, f); return next_file++; },
        page_append: (p, n) => { const f = open_files.get(next_file - 1); if (f) files.set(f, join(files.get(f), copy(p, n))); },
        page_close: fd => { open_files.delete(fd); },
        page_room: (p, n) => { stack = ((p >>> 0) + 15) & ~15; fresh(); i32[stack >> 2] = stack + 16; i32[(stack >> 2) + 1] = (p >>> 0) + n - 16; },
        getentropy: (p, n) => { fresh(); crypto.getRandomValues(u8.subarray(p >>> 0, (p >>> 0) + n)); return 0; },
    });

    // --- Start ------------------------------------------------------------------------------------
    // The program believes that it never stops. At the end of a frame its stack is put away
    // (this is what Asyncify adds to it), and the next frame puts it back.
    env.eglSwapBuffers = () => {
        if (program.asyncify_get_state() === 2) {
            program.asyncify_stop_rewind();
            return 1;
        }
        // A tap shorter than a frame is still seen by everything in that frame.
        mouse.tap.fill(0);
        program.asyncify_start_unwind(stack);
        return 1;
    };
    try {
        const [code, packed] = await Promise.all([unpack(GAME_CODE), unpack(GAME_FILES)]);
        GAME_CODE = GAME_FILES = "";
        read_tar(packed);
        const kept_names = ["save.json", "settings.json"];
        try { for (let i = 0; i < localStorage.length; i++) { const k = localStorage.key(i); if (k.startsWith(store + "saves/")) kept_names.push(k.slice(store.length)); } } catch { /* A private window. */ }
        for (const name of kept_names) {
            let kept = null;
            try { kept = localStorage.getItem(store + name); } catch { /* A private window. */ }
            if (kept !== null) files.set(name, bytes_of.encode(kept));
        }
        const module = await WebAssembly.compile(code);
        for (const x of WebAssembly.Module.imports(module)) if (x.kind === "function" && !(x.name in env)) env[x.name] = () => -1;
        await unpack_sounds();
        program = (await WebAssembly.instantiate(module, { env })).exports;
        memory = program.memory;
        if (program.__wasm_call_ctors) program.__wasm_call_ctors();
    } catch (e) {
        console.error(e);
        return stop("Игра не загрузилась: " + e.message);
    }
    const turn = () => {
        try {
            const again = program.asyncify_get_state() === 0 && turn.on;
            if (again) program.asyncify_start_rewind(stack);
            turn.on = true;
            program.main(0, 0);
            if (program.asyncify_get_state() === 1) {
                program.asyncify_stop_unwind();
                requestAnimationFrame(turn);
                if (!$("cover").hidden && !turn.shown) { $("cover").hidden = true; turn.shown = true; }
                return;
            }
            if (phone) return phone.leave();
            if ($("cover").hidden) stop("Игра закончилась. Обнови страницу, чтобы начать снова.");
        } catch (e) {
            console.error(e);
            stop("Игра остановилась из-за ошибки: " + e.message);
        }
    };
    canvas.focus();
    if (matchMedia("(pointer: coarse)").matches && !matchMedia("(pointer: fine)").matches) pad_shown();
    requestAnimationFrame(turn);
}
