# AI texture upscaling model

`FamUpscaler.bin` is the network the game uses to upscale its textures on each player's own
machine (Options → Advanced Graphics → AI Upscaling). No upscaled game textures are shipped: each
machine makes its own the first time a texture is seen and keeps them in its data folder
(`TextureCache`), together with material maps made from them (surface slope, roughness and the
openness of broad hollows) that the lighting uses.

It is Real-ESRGAN's compact general model, `realesr-general-x4v3.pth` (release v0.2.5.0,
SHA-256 `8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292`), BSD-3-Clause (see
`LICENSE-Real-ESRGAN.txt`), converted to whole numbers so that every machine produces exactly
the same textures, whether on the graphics card or the processor, Mac or PC: 8-bit weights,
15-bit values between layers, exact integer sums and rescaling (see
`Core/GeneralsX/Drivers/Graphics/Source/FamUpscaler.cpp`, and `Metal/Source/MetalUpscaler.mm`
for the graphics card, which checks itself against the processor's results when it starts).

The project's large model (`RealESRGAN_x4plus`) was used for a while. It needs 15 times the work
and, with the correction the game applies afterwards, came out no better: on six photographs
halved and enlarged again, 30.30 dB against 30.32 dB for this one.

To rebuild it (the result is byte-for-byte reproducible):

    python3 -I scripts/upscaler/readpth.py realesr-general-x4v3.pth <dir>      # weights.f32
    clang++ -O3 -std=c++20 -ffp-contract=off -ICore/GeneralsX/Drivers/Graphics/Include \
        scripts/upscaler/build_upscaler_model.cpp Core/GeneralsX/Drivers/Graphics/Source/FamUpscaler.cpp -o build_model
    build_model <dir>/weights.f32 FamUpscaler.bin <calibration images...> [-- <check images...>]

The value ranges were measured on macOS's own desktop-picture thumbnails (every image whose
position in `/System/Library/Desktop Pictures/.thumbnails/*.heic`, sorted and counted from 0, is
not a multiple of 4, converted to 24-bit BMP and quartered), so they stay on that machine; only
the resulting numbers are part of the model.
