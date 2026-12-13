#!/bin/bash
# From Appl/EnsUpd, run bash Art/leaf.sh ~/Downloads > Art/leaf.pcx
# Write the PCX to standard output. Use ImageMagick 7.
set -eu
src=$(realpath "$1")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
for i in 1 2; do
    magick "$src/leaf$i.png" -alpha set -fuzz 13% -fill none -draw 'alpha 0,0 floodfill' -fuzz 0 -background magenta -alpha background leaf$i.miff
done
# Use the alpha mask for the outside edge. Select the veins by color.
for entry in 'VGA 1 48 30 30' 'EGA 1 48 22 30' 'HGC 1 48 20 30' 'Tool 2 15 15 15'; do
    set -- $entry
    cutoff=42
    threshold=0.36; test "$1" != Tool || threshold=0.475
    magick leaf$2.miff -filter Box -resize $3x$4! -channel A -threshold $cutoff% +channel -gravity center -background none -extent $3x$5 base.miff
    magick base.miff -alpha extract -morphology EdgeIn Diamond:1 edge.miff
    magick base.miff -alpha off -channel RGB -fx 'g<0.44?0:r>0.8&&b>0.55?1:r>0.425?(channel(1,1,0.33333)):g>0.82?channel(0.33333,1,0.33333):channel(0,0.66667,0)' +channel \( edge.miff -negate \) -compose Multiply -composite \( base.miff -alpha extract \) -compose CopyOpacity -composite -background magenta -alpha remove -alpha off $1.png
    magick base.miff -alpha off -channel R -fx "r>$threshold&&b<0.34&&r>0.5*g-0.065?1:0" +channel -channel R -separate +channel edge.miff -compose Lighten -composite \( base.miff -alpha extract \) -compose Darken -composite -negate -colorspace sRGB -fill magenta -opaque white $1M.png
done
# Select the light veins before reduction for the 13-row CGA frame.
magick leaf1.miff -channel R -fx 'r>0.63&&b<0.44?1:0' +channel -channel R -separate +channel -background black -alpha remove -filter Box -resize 48x13! -gravity center -extent 48x14 veins.png
magick leaf1.miff -alpha extract -filter Box -resize 48x13! -threshold 42% -gravity center -background black -extent 48x14 -morphology EdgeIn Diamond:1 outline.png
magick veins.png -threshold 15% outline.png -compose Lighten -composite d15.png
magick d15.png -negate -colorspace sRGB -fill magenta -opaque white CGAM.png
# Center the seven-row tool frame at twice the resolution.
magick leaf2.miff -alpha extract -filter Box -resize 30x14! -gravity center -background black -extent 30x20 -resize 15x10! -threshold 25% -morphology EdgeIn Diamond:1 tiny.png
magick tiny.png -negate -colorspace sRGB -fill magenta -opaque white TinyM.png
magick VGA.png VGAM.png EGA.png HGCM.png CGAM.png Tool.png ToolM.png TinyM.png -background magenta -gravity west -append -type Palette -depth 4 leaf.pcx
cat leaf.pcx
