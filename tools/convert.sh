#!/bin/bash
# Converte mosaicos GeoTIFF MDT da DGT em data/heightmap.png + data/terrain.txt
# Utilização: tools/convert.sh tile1.tif tile2.tif ...    (SPACING=5 metros por omissão)
set -e
[ $# -gt 0 ] || { echo "Usage: $0 tiles.tif ..."; exit 1; }
SPACING=${SPACING:-5}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

gdalbuildvrt -q "$TMP/all.vrt" "$@"
gdalwarp -q -r average -tr "$SPACING" "$SPACING" "$TMP/all.vrt" "$TMP/area.tif"
read -r MIN MAX < <(gdalinfo -json -mm "$TMP/area.tif" | python3 -c 'import json,sys; b=json.load(sys.stdin)["bands"][0]; print(b["computedMin"], b["computedMax"])')
# Os píxeis sem dados ficam na altura mínima
gdal_translate -q -of PNG -ot UInt16 -scale "$MIN" "$MAX" 0 65535 "$TMP/area.tif" data/heightmap.png
rm -f data/heightmap.png.aux.xml
echo "$SPACING $MIN $MAX" > data/terrain.txt
echo "Done: heights from $MIN to $MAX m"
