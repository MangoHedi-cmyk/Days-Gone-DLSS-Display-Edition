# Build both editions from the change set

Use a Windows x64 developer PowerShell with MSVC 2022 C++ tools, a Windows SDK containing dxc and dxil.dll, Git, CMake 3.25+, Ninja and Python 3.10+. An ordinary installation only needs the prerequisites in [README.md](README.md).

## Prepare the source

From this checkout, run the following command using a new destination outside the repository.

```powershell
python tools/prepare.py --out ../dg-build/source
```

The script verifies the SHA-256 digests of the [Days Gone DLSS base](https://github.com/teemupynnonen/days-gone-dlss/tree/827b966f6f6bb392010b997ed315f2e8be31e477), [RenoDX color shader and license](https://github.com/clshortfuse/renodx/tree/bfdb52d3c75a943690ab8eb9e6716bc2ed509492/src/games/daysgone) before use. The optional `--cache <folder>` accepts these exact inputs as daysgone.zip, psycho_test11.hlsl and RenoDX-LICENSE.txt. Both builds run the shader tests. Only the RenoDX edition embeds that transform in the add-on.

Each JSON change file records the base and result hashes and ordered edits in original line coordinates. Reused base lines are referenced by index. The script checks the result before adding our new files. Original projects and their history stay outside this checkout.

## Compile, test and package

CMake obtains pinned build inputs such as MinHook, DXC hashing code, FidelityFX, ReShade headers and the NVIDIA SDKs. Review the upstream licenses and [runtime terms](docs/Runtime-Terms.txt) before building or distributing.

```powershell
$ErrorActionPreference = 'Stop'
foreach ($edition in 'standard','reno') {
    $enabled = if ($edition -eq 'reno') { 'ON' } else { 'OFF' }
    $build = "../dg-build/build-$edition"
    cmake -S ../dg-build/source -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded -DBUILD_TESTING=ON "-DDG_WITH_RENODX=$enabled"
    if ($LASTEXITCODE) { throw "Configure failed for $edition" }
    cmake --build $build --parallel 8
    if ($LASTEXITCODE) { throw "Build failed for $edition" }
    ctest --test-dir $build --output-on-failure
    if ($LASTEXITCODE) { throw "Tests failed for $edition" }
    cmake --install $build --component addon --prefix "../dg-build/stage-$edition"
    if ($LASTEXITCODE) { throw "Staging failed for $edition" }
}
python tools/package.py --stages ../dg-build --out ../dg-releases
```

The packaging script reads only the named add-on, the clean INI, seven hash-checked NVIDIA runtime files and the applicable notices from each stage. It adds the guide, runtime terms and a file manifest. The two archives go outside the source checkout. Release tags describe the change set. Source archives from GitHub do not install the mod.

Review [testing notes](docs/TESTING.md) and the distribution checklist in the runtime terms before publication. Neither script publishes, launches the game, installs anything into it or modifies a driver profile.
