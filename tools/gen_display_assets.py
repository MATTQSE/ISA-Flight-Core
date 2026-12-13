"""Materials for the pictures of the targeting pod and of the Maverick's seeker: the engine's thermal imaging with a
white hot and a black hot palette, and black and white for the daylight camera."""
import pathlib

from PIL import Image

from gen_missile_assets import COLOUR_MAP, ROOT, guid, plain_meta, texture_meta, write

for index, (name, first, last) in enumerate((("WHOT", 0, 255), ("BHOT", 255, 0))):
    # coldest on the left, hottest on the right
    palette = Image.new("RGBA", (256, 4))
    for x in range(256):
        v = round(first + (last - first) * x / 255)
        # white hot: the ground sits high in the range and burns out unless the middle is held down
        if name == "WHOT":
            v = round(225 * (x / 255) ** 2.4)
        for y in range(4):
            palette.putpixel((x, y), (v, v, v, 255))
    texture = "Assets/Displays/Data/ISA_FC_Palette_%s.edds" % name
    (ROOT / texture).parent.mkdir(parents=True, exist_ok=True)
    palette.save(ROOT / texture.replace(".edds", ".png"))
    write(ROOT / (texture + ".meta"), texture_meta(guid(0xC011 + index), texture, COLOUR_MAP))

    emat = "Assets/Displays/ISA_FC_FLIR_%s.emat" % name
    write(ROOT / emat, 'ThermalImagingEffect {\n TempConversionTex "%s%s"\n TempConversionTexRowIndex 0\n TemperatureConversionMethod AutomaticHistogramEq\n DownsizeMethod Blur\n GhostingAmount 0.7\n SimOverrideValues 1\n SimForceRecomputeTableOnChange 1\n SimTemperatureSkyMax -68\n SimTemperatureWaterMin -29.7\n'
          '}\n' % (guid(0xC011 + index), texture))
    write(ROOT / (emat + ".meta"), plain_meta(guid(0xC001 + index), emat, "EMATResourceClass"))
    print(emat)

# the feeds' own tone mapping, as the game's picture in picture sights have it, without their lens and reticle
emat = "Assets/Displays/ISA_FC_FeedHDR.emat"
write(ROOT / emat, chr(10).join((
    "HDREffect {",
    " TargetBrightness 0.18",
    " SpeedDarkToBright 20",
    " SpeedBrightToDark 20",
    " ToneMapping Linear",
    " HDR 0",
    " BloomIntensity 0",
    " DesaturationWeights 0.299 0.587 0.114 0",
    "}", "")))
write(ROOT / (emat + ".meta"), plain_meta(guid(0xC004), emat, "EMATResourceClass"))
print(emat)

emat = "Assets/Displays/ISA_FC_Mono.emat"
write(ROOT / emat, "ColorsEffect {\n Enabled 1\n Saturation 0\n}\n")
write(ROOT / (emat + ".meta"), plain_meta(guid(0xC003), emat, "EMATResourceClass"))
print(emat)
