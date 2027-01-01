# AMD FSR SDK

FSR 3.1 and FSR 4 for the D3D12 version of the game, see `src/extras/fsr.cpp`.

These headers and the files below are from version 2.4.0 of the
[AMD FSR SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK),
commit `7539ae8b6568ad29ed78a753404351daf3b5cca7`. Nothing in them was changed.

## Files the game needs

They're not in this repository because of their size. The builds from GitHub Actions have them already.
If you build the game yourself, put them next to `reVC_dx12.exe`:

* [amd_fidelityfx_loader_dx12.dll](https://raw.githubusercontent.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/7539ae8b6568ad29ed78a753404351daf3b5cca7/Kits/FidelityFX/signedbin/amd_fidelityfx_loader_dx12.dll)
* [amd_fidelityfx_upscaler_dx12.dll](https://raw.githubusercontent.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/7539ae8b6568ad29ed78a753404351daf3b5cca7/Kits/FidelityFX/signedbin/amd_fidelityfx_upscaler_dx12.dll)

The game works without them, there's just no FSR 3.1 and FSR 4 in the menu.
FSR 4 is also missing if the graphics card or its driver doesn't support it.

## License

See `LICENSE.md` and `3RDPARTYNOTICE.md`. They have to be with the files when these are passed on.
