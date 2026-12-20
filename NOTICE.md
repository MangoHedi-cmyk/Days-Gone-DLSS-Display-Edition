# Original authors and notices

## Days Gone DLSS by Bustanity

Display Edition is an unofficial fork of **[Days Gone DLSS 1.7.2 by Bustanity](https://github.com/teemupynnonen/days-gone-dlss/tree/827b966f6f6bb392010b997ed315f2e8be31e477)**. The upstream commit is `827b966f6f6bb392010b997ed315f2e8be31e477`.

Bustanity implemented the original integration with the game, including DLAA and Super Resolution, Frame Generation, Reflex, the motion and depth inputs, the HUD-free frame, the presentation bridge and ReShade controls. Display Edition extends that work. See the [change history](CHANGELOG.md) for what changed here.

### Display Edition contributors

- [**MangoHedi-cmyk**](https://github.com/MangoHedi-cmyk) directed the fork, selected the features and tested the RenoDX integration in game.
- [**OpenAI Codex**](https://github.com/codex) assisted with implementation, automated tests, packaging and documentation.

### Original license

The original project's MIT notice follows. The compiled packages also carry this notice in `Licenses/LICENSE`.

```text
MIT License

Copyright (c) 2026 Bustanity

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

## RenoDX

The compatibility build uses work by [Carlos Lopez Jr. and RenoDX contributors](https://github.com/clshortfuse/renodx/tree/bfdb52d3c75a943690ab8eb9e6716bc2ed509492/src/games/daysgone), including the shader used by the Days Gone integration. [OopyDoopy](https://github.com/OopyDoopy/renodx/releases/tag/snapshot) provides the separate Days Gone RenoDX add-on. The original RenoDX license follows.

```text
MIT License

Copyright (c) 2025 Carlos Lopez Jr.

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

## Other components

ReShade, MinHook, ImGui, AMD FidelityFX, DirectX Shader Compiler, NVIDIA DLSS, NGX, Reflex and Streamline retain their own licenses. See the [runtime terms](docs/Runtime-Terms.txt) and the component notices included with the corresponding build. The notices above do not grant rights to the game or proprietary runtimes.
