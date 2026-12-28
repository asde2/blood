# Third-Party Notices

Blood Engine (the `engine`, `editor` and supporting packages in this repository) is not affiliated with the projects below. The repository includes the following third-party source code, SDK libraries and binaries. Each remains under its own license.

| Component | Files / places | License | Copyright and upstream |
|---|---|---|---|
| **ANGLE** (OpenGL ES over Direct3D/Vulkan) | `gles/angle/`, `gles/linux/`, `gles/mac/`, `engine/build/mac/`, `engine/build/libEGL.dll`, `engine/build/libGLESv2.dll` | BSD-3-Clause | The ANGLE Project Authors / Google LLC — <https://chromium.googlesource.com/angle/angle> |
| **SDL3** (windows, input and sound on macOS) | `gles/sdl3/`, `gles/mac/libSDL3.dylib`, `engine/build/mac/libSDL3.dylib` | Zlib | © Sam Lantinga — <https://github.com/libsdl-org/SDL>; text in `gles/mac/LICENSES.txt` |
| **NVIDIA DLSS** | `engine/build/nvngx_dlss.dll` | NVIDIA DLSS License | © NVIDIA Corporation — <https://github.com/NVIDIA/DLSS/blob/main/LICENSE.txt>; see also `engine/build/DLSS и FSR.txt` |
| **AMD FidelityFX Super Resolution** | `engine/build/amd_fidelityfx_loader_dx12.dll`, `engine/build/amd_fidelityfx_upscaler_dx12.dll` | MIT | © Advanced Micro Devices, Inc. — <https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK> |
| **Vulkan Loader** | `engine/build/vulkan-1.dll` | Apache License 2.0 | The Khronos Group Inc. — <https://github.com/KhronosGroup/Vulkan-Loader> |
| **SMAA** | `engine/smaa.blood` | MIT | © 2013 Jorge Jimenez, Jose I. Echevarria, Belen Masia, Fernando Navarro, Diego Gutierrez — <https://github.com/iryoku/smaa> |
| **Inter** (fonts) | `engine/build/assets/fonts/`, copies under `engine/build/projects/*/assets/fonts/` | SIL Open Font License 1.1 (the bundled license file mentions OFL-1.1 and Apache-2.0) | The Inter Project Authors — <https://github.com/rsms/inter>; full bundled text in `Inter license.txt` |
| **minimp3** | `sound/minimp3.h` | CC0 1.0 Universal / public domain | lieff and contributors — <https://github.com/lieff/minimp3> |
| **stb_vorbis** | `sound/stb_vorbis.c` | Public domain / MIT (dual, see end of file) | Sean Barrett — <https://github.com/nothings/stb> |
| **VST3 C API** | `rack/vst3_c_api.h` | BSD-3-Clause | © 2025 Steinberg Media Technologies GmbH — <https://github.com/steinbergmedia/vst3_c_api> |
| **CLAP** | `rack/clap.h` | MIT | © 2021 Alexandre BIQUE — <https://github.com/free-audio/clap> |

`engine/build/blood_upscale.dll` is built from this project's own `gles/upscaler.c`. The Blood compiler and its runtime are not included in this repository; Blood is MIT-licensed — <https://github.com/anomalyco/blood>.

## MIT License

The MIT-licensed components above are used under the following terms:

```text
Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## BSD 3-Clause License (ANGLE, VST3 C API)

Copyright notices are in the respective upstream projects and source files. The license terms are:

```text
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

## Other licenses

- **NVIDIA DLSS**: use and redistribution are governed by the NVIDIA DLSS License linked above. Read it before distributing a game or this repository. The bundled `engine/build/DLSS и FSR.txt` states NVIDIA's attribution request.
- **AMD FidelityFX**: MIT text above, with AMD's copyright notice.
- **Apache License 2.0** (Vulkan Loader): full text at <https://www.apache.org/licenses/LICENSE-2.0>. The loader is part of the Vulkan SDK/Loader project.
- **CC0 1.0** (minimp3): <https://creativecommons.org/publicdomain/zero/1.0/>.
- **SIL Open Font License 1.1** (Inter): full text is included with the fonts in `engine/build/assets/fonts/Inter license.txt`.
- **stb_vorbis**: the license information is at the end of `sound/stb_vorbis.c` (public domain or MIT, at your option).

This notice is a summary, not legal advice. Before commercial redistribution, verify the current upstream licenses and include any full license texts your distribution requires.
