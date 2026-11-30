# LumaUI v1.17.7 - Direct2D effect GUID link hotfix

The v1.17.6 frosted-glass GPU path uses `CLSID_D2D1GaussianBlur` and `CLSID_D2D1Crop` from the Windows SDK `d2d1effects.h` declarations. Their GUID definitions are supplied by `dxguid.lib`.

`FrostedGlassBackdrop.cpp` now emits:

```cpp
#pragma comment(lib, "dxguid.lib")
```

Because the directive is embedded in the object stored in `LumaUI.lib`, applications linking the static LumaUI library resolve the effect CLSIDs without requiring every application project to manually add `dxguid.lib`.

No frosted-glass runtime behavior changed from v1.17.6.
