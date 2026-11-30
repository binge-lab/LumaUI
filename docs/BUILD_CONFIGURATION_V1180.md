# LumaSln v1.18.0 - solution integration and Release build policy

## Root solution

`LumaSln.sln` now contains four build projects:

- LumaKit
- LumaUI
- LumaDesigner
- LumaDemo (`Examples\LumaDemo\LumaDemo.vcxproj`)

LumaDemo participates in Debug/Release for both Win32 and x64. Its project references continue to define the LumaKit/LumaUI build ordering, and the root solution also records these dependencies explicitly.

## Release runtime and mitigation switches

All project-owned `.vcxproj` files contain a Release-only `ReleaseSecurityRuntimePolicy` item-definition group.

Compiler settings for every Release target:

- `RuntimeLibrary = MultiThreaded` -> `/MT`
- `BufferSecurityCheck = false` -> `/GS-`
- `SDLCheck = false` -> `/sdl-` (required here because `/sdl` overrides `/GS-`)

Linker setting for Release executable targets (LumaDesigner and LumaDemo):

- `DataExecutionPrevention = false` -> `/NXCOMPAT:NO`

LumaKit and LumaUI are static libraries and therefore have no final PE link step; NXCOMPAT is not applicable to their `.lib` outputs.

Debug settings are intentionally unchanged.
