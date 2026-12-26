# gles — OpenGL ES 2.0 / 3.x для Blood (Windows / ANGLE)

Полноценная обёртка над OpenGL ES и EGL: сырые FFI-привязки ко всему ядру
GLES 3.2 и EGL 1.5 плюс типизированный безопасный слой для разработки
графики и игровых движков.

- **Сырой слой (`raw.blood`)**: 357 функций GLES 3.2 (`gl*`) и 44 функции
  EGL 1.5 (`egl*`), 1001 GL-константа и 165 EGL-констант. Сгенерировано из
  Khronos `gl.xml` / `egl.xml` скриптом `tools/gen_bindings.py`.
- **Типизированный слой** (namespace `gles`): окно и ввод, EGL-контекст,
  ошибки, состояния рендера, буферы и VAO, шейдеры/программы/юниформы,
  текстуры и сэмплеры, фреймбуферы/рендербуферы, query и sync-fence,
  чтение пикселей, рефлексия и информация о драйвере.
- **Бэкенд**: ANGLE (`libEGL.dll` + `libGLESv2.dll`), реальный ES 3.0
  контекст (2.0 опционально) через Direct3D 11.

## Подключение к проекту

Пакет лежит в `gles/` и подключается как workspace-зависимость:

```blood
// workspace.blood (в корне)
Workspace { members: ["gles", "my-engine"] }

// my-engine/package.blood
Package {
    name: "my_engine"
    entry: "my_engine.main"
    deps: [
        Dep {
            name: "gles"
            source: .Path { path: "../gles" }
            allow_ffi: true
        }
    ]
}
```

В точке входа (или в тесте) один раз поднимаются сервисы библиотеки:

```blood
pub fn main() -> u8 needs { std.sys.Stdio } {
    provide { gles.Win, gles.Egl, gles.Gles, gles.Shim } {
        try {
            engine_main()?
        } catch {
            gles.WindowError.CreateFailed => 1u8
            gles.ContextError.NoDisplay => 1u8
            // ... остальные варианты
        }
    }
}
```

Рядом с собранным `.exe` должны лежать `libEGL.dll` и `libGLESv2.dll`
(готовые копии и импорт-библиотеки — в `gles/angle/`).

Сборка на Windows требует Clang 16+ (`$BLOOD_CC`) и MSVC/SDK для линковки
(стандартные требования Blood для Windows).

## Минимальный пример

```blood
provide { gles.Win, gles.Egl, gles.Gles, gles.Shim } {
    let window = gles.Window.open("engine", 1280u32, 720u32)?
    let ctx = gles.Context.create_default(window)?   // ES 3.0, RGBA8, depth24, vsync
    let program = gles.Program.from_sources(vertex_src, fragment_src)?

    while (window.poll()) {
        gles.viewport(0i32, 0i32, window.width(), window.height())
        gles.clear_color(gles.Color.rgb(0.05, 0.07, 0.12))
        gles.clear(gles.GL_COLOR_BUFFER_BIT)
        gles.Program.use(program)
        gles.draw_arrays(gles.Primitive.Triangles, 0i32, 3i32)
        let _ = ctx.swap_buffers()
        if (window.key_down(gles.KEY_ESCAPE)) { break }
    }

    gles.Program.destroy(program)
    ctx.destroy()
    window.destroy()
}
```

При ошибках `Window.open`, `Context.create`, `Program.from_sources` в
`fails`-строке будут типизированные ошибки `WindowError`, `ContextError`,
`ProgramError` (с логом компиляции/линковки).

## Модули

| Файл | Что содержит |
|---|---|
| `raw.blood` | Сгенерированные GL/EGL константы и `extern service Gles` / `Egl`. |
| `window.blood` | `extern service Win` (Win32-шим), `extern service Shim` (C-хелперы), `Window`, `WindowError`, `Key`/`KEY_*`, `MouseButton`. |
| `egl.blood` | `ContextOptions`, `ContextError`, `Context` (`create`, `create_default`, `swap_buffers`, `make_current`, `set_vsync`, `destroy`, `major/minor`). |
| `core.blood` | `Error`/`take_error`/`clear_errors`, `Color`, `ColorMask`, типизированные enum'ы (`Primitive`, `BlendFactor`, `CompareFunc`, `CullFace`, `Winding`, `Capability`, `BufferTarget`, `BufferUsage`, `IndexType`, `VertexType`, `TextureTarget`, `CubeFace`, `PixelFormat`, `PixelType`, `InternalFormat`, `SamplerFilter`, `SamplerWrap`, `Attachment`, `FramebufferStatus`, `QueryTarget`, `FenceStatus`, `InfoString`), функции состояния рендера (`viewport`, `clear*`, `enable/disable`, `depth_*`, `cull_*`, `blend_*`, `scissor*`, `color_mask`, ...), `get_int/float/bool`, `info_string`, `extensions`, `has_extension`, `read_pixels`. |
| `buffer.blood` | `Buffer` (`allocate`, `upload_bytes/f32/u16/u32/i16/i32`, `update_*`, `bind`, `bind_base`, `bind_range`, `destroy`), `VertexArray` (`attribute`, `attribute_integer`, `instancing`, `enable/disable_attribute`), функции рисования (`draw_arrays*`, `draw_elements*`, `draw_elements_base_vertex`). |
| `shader.blood` | `Shader` (ручная компиляция), `Program` (`from_sources`, `attach`, `link`, `use`, `uniform`, рефлексия `uniform_count/active_uniform/attribute_count/active_attribute`), `Uniform` (`set_f32/i32/u32/vec2/3/4/ivec*`, `set_mat3/4`, массивы, `set_sampler`), uniform blocks (`uniform_block_index/count/size/name`, `bind_uniform_block`). |
| `texture.blood` | `Texture` (2D, cube, 3D, 2D array; `allocate/upload/storage/sub_upload`, f32-варианты, multisample storage, `generate_mipmap`, `bind_unit`, `set_wrap/set_filter`), `Sampler` (wrap/filter/parameters). |
| `framebuffer.blood` | `Renderbuffer` (`storage`, `storage_multisample`), `Framebuffer` (`attach_texture`, `attach_texture_target/layer`, `attach_renderbuffer`, `status`, `is_complete`, `draw_buffers`, `blit_framebuffer`), `Query`, `Fence`. |

## Покрытие и особенности

- **GLES 3.2 core**: все команды ядра, включая VAO, instancing, UBO,
  transform feedback, queries, sync, multisample, 3D/array textures,
  `glTexStorage*`, integer/sRGB-форматы, `glReadPixels`/`glReadnPixels`.
- **EGL 1.5**: создание display/config/context/surface, pbuffer, sync,
  `eglSwapInterval`, запросы атрибутов; контекст ES 2.0 или ES 3.x по
  `ContextOptions.version`.
- **Типы**: GL-хендлы (buffer/texture/shader/program/VAO/FBO/RBO/sampler/
  query/fence) — лёгкие `@derive(Copy)` структуры-обёртки вокруг `u32/u64`;
  владение явное (`destroy`), без скрытых аллокаций.
- **Точность FFI**: `GLboolean` — `u8`, целочисленные массивы — `[i32]/[u32]`
  через `@ptr`, `const void*` — `Option<[u8]>`/типизированные C-хелперы для
  `f32/u16/u32/i16/i32`, строки — `str`/`std.ffi.CStr`, вывод в
  `@ptr mut`-буферы. Для изменяемых выходных массивов используется `@ptr mut`.
- **Память и производительность**: хендлы копируются свободно; горячий путь
  (draw/uniform) не аллоцирует; рефлексия использует стековые буферы.

## Ограничения прототипа

- Платформа окна — Windows (Win32-шим); сами GL/EGL-биндинги переносимы.
- `Context` рассчитан на один активный display/context на процесс (типично
  для игры); несколько независимых окон можно открыть, но EGL display
  разделяемый — вызывайте `destroy` перед созданием нового контекста.
- Высокоуровневый слой не покрывает редкие возможности (transform feedback
  объекты, debug-callbacks, compute pipelines) — они доступны через сырые
  `Gles`/`Egl` сервисы.
- ANGLE обеспечивает ES 3.0 на D3D11; функции ES 3.1/3.2 (compute,
  geometry/tessellation) присутствуют в сыром слое, но их поддержка зависит
  от ANGLE-сборки и GPU.
- `read_pixels`/f32-варианты не проверяют размер буфера — вызывающий код
  обязан передать `[T]` достаточной длины (`width * height * channels`).
  Для f32-пикселей используйте `PixelType.Float`-совместимые форматы.

## Пересборка сырого слоя

```sh
python tools/gen_bindings.py gl.xml egl.xml > raw.blood
```

Без аргументов скрипт скачает `gl.xml` и `egl.xml` из Khronos-репозиториев.
