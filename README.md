# BikeTrail

Computer Graphics final project: a mountain bike trail on real terrain near Covilhã (C++ and OpenGL).

## Setup
Fedora:

    sudo dnf install gcc-c++ make glfw-devel glew-devel glm-devel

Ubuntu:

    sudo apt install g++ make libglfw3-dev libglew-dev libglm-dev

`stb_image.h` is already in `include/`.

## Run
    make run

## Controls
| Key | Action |
|---|---|
| W or Space | Start pedalling (Space also stops) |
| S | Brake |
| A / D | Steer left / right |
| Shift | Sprint (also moves the free camera faster) |
| Arrows | Free camera: move forward / back and turn |
| X / Z | Zoom in / out |
| C | Free camera, first person, third person |
| Esc | Quit |

The cyclist slows down uphill and speeds up downhill.

## Terrain data
- Source: Copernicus DEM GLO-30 (the DGT site was unavailable).
- Area: latitude 40.25 to 40.31, longitude -7.58 to -7.50 (about 6.8 x 6.7 km).
- Size: 228 x 224 samples, one every 30 m, altitudes 440 to 1754 m.
- It is a surface model, so heights include vegetation and buildings.
- `data/heightmap.png` is the 16-bit heightmap; `data/terrain.txt` holds spacing, minimum and maximum height.

The converted data is included, so the steps below are only needed to rebuild it.
Install `gdal` (Fedora) or `gdal-bin` (Ubuntu) and `python3`, then:

    T=Copernicus_DSM_COG_10_N40_00_W008_00_DEM
    curl -f -o /tmp/tile.tif https://copernicus-dem-30m.s3.amazonaws.com/$T/$T.tif
    gdalwarp -overwrite -t_srs EPSG:3763 -tr 30 30 -r bilinear -te_srs EPSG:4326 -te -7.58 40.25 -7.50 40.31 /tmp/tile.tif /tmp/serra.tif
    SPACING=30 bash tools/convert.sh /tmp/serra.tif

Attribution (include in the report): produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and
© Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA;
all rights reserved.

## Trail
The route in `data/trail.txt` follows a road, traced from Google Maps coordinates.
Each line is `u v`, from 0 to 1, measured from the top-left of the heightmap.

To change it, open `tools/trail_editor.html` in a browser, load `data/heightmap.png`,
add the points, download `trail.txt` and replace `data/trail.txt`.
The editor assumes the area above; update its limits if you change the terrain.

## Project layout
    src/camera    camera modes
    src/input     keyboard
    src/terrain   heightmap loading and mesh
    src/trail     spline and route
    shaders       GLSL
    tools         data conversion and route editor
    data          terrain and route (data/test has made-up test terrain)

## Note
The project uses OpenGL 4.1, the maximum in WSL with Intel Iris Xe.
Compute shaders need 4.3 (native Windows or another machine).

