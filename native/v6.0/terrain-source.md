# Terrain preparation • Corvid Point backgrounds

## Elevation source

The primary option was the [Environment Agency 2022 1 m terrain composite](https://environment.data.gov.uk/dataset/13787b9a-26a4-4775-8523-806d13af58fc). Its WCS returned a rate-limit message twice. No English elevation values were used.

The fallback is the [USGS 3DEP one-metre DEM collection](https://data.usgs.gov/datacatalog/data/USGS%3A77ae0551-c61e-4979-aedd-d797abdcde0e). The USGS metadata identifies the products as public domain. [The National Map result](https://tnmaccess.nationalmap.gov/api/v1/products?datasets=Digital%20Elevation%20Model%20%28DEM%29%201%20meter&bbox=-124.214,43.395,-124.19,43.424&prodFormats=GeoTIFF&outputFormat=JSON) selected the Oregon South Coast near Coos Bay. The intended use is terrain shape and drainage for a fictional estuary. No real buildings or town layout are imported.

| Item | Value |
|---|---|
| Source tile | [USGS 1 Meter 10 x40y481 OR_SouthCoast_2019_A19](https://prd-tnm.s3.amazonaws.com/StagedProducts/Elevation/1m/Projects/OR_SouthCoast_2019_A19/TIFF/USGS_1M_10_x40y481_OR_SouthCoast_2019_A19.tif) |
| Original SHA-256 | `7c54e311592ad58aa562b04349408e32bec1c3e62c76badd1e72ee7a358f0e79` |
| Measurement grid | 10,012 × 10,012 at 1 m per sample, NAD83 / UTM zone 10N, EPSG 26910 |
| Northwest corner | 399,994 m east, 4,810,006 m north, rounded to 1 mm |
| Heights | NAVD88 in metres, float32, −999999 is missing |
| Local cache | %LOCALAPPDATA%/RedLineFPV/V6Lab/Terrain01f |
| Import convention | Unsigned little-endian 16-bit heights at 1 cm per unit above or below 32768. Landscape Z scale 128, XY scale 100. |

Conversion and coverage check (development files) · 1 km coverage bins (development files). Each entry gives percent valid, minimum and maximum height rounded down to metres.

The selected 2,017 × 2,017 window starts at column 5950 and row 7900. Its northwest corner is E 405944, N 4802106. All cells have survey data. The original height range is −0.131 to 188.469 m. No interpolation or vertical exaggeration was applied. The local file `shore.r16` has SHA-256 `e9efd5634893f1f76a68e4410a27d7bc208069c34d65f59cb1759b200cf4c2e3`. Recreate with `python -B flight60/build/coast01f.py 5950 7900 2017`.

## Distant relief

The combined review uses the [N43 W125 GLO-30 surface](https://copernicus-dem-30m.s3.amazonaws.com/Copernicus_DSM_COG_10_N43_00_W125_00_DEM/Copernicus_DSM_COG_10_N43_00_W125_00_DEM.tif) at distance. Conversion (development files) resamples around 43.36° N, 124.21° W with bilinear interpolation on a 30 m grid. The 1,025 × 1,025 array starts at the south edge. The source SHA-256 is `443b3c821caa3c0559e890cb2765c34b83099bc8c563b7c06ab5b0be0f201eda`. The intermediate `horizon.npy` SHA-256 is `f1f2357be255b6bc8aba914bab0a419d0d8e5a8a2f59df80477d7af6c9df85c4`.

The in-game shore, height transitions and industrial platform are art directed. The terrain builder (development files) creates a fictional coast from these samples. The prior 01de installation retains its original background. See [legal notice and licence](GRAPHICS-CREDITS.md#legal-notice-for-the-modified-distant-terrain).
