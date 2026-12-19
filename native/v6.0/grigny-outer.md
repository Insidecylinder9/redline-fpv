# La Rotonde · Rhône valley to the horizon

The new elevation preparation script projects **124 × 124 km** of Copernicus GLO-30 around Badan. Every bearing has at least 62 km of coverage in the source grid. The [IGN survey](grigny-sources.md) provides the local ground reference. The outer data is a surface model and can include the height of vegetation and buildings.

## Registration

The center is 839391 m east, 6501971 m north in [Lambert-93, EPSG:2154](https://epsg.io/2154). The script uses inverse Lambert projection on GRS80, reads the native geographic point samples, and interpolates bilinearly across tile boundaries. The grid spacing is 30.2734375 m. Its 4,097 rows run north to south and columns run west to east. Both edges are included. The elevation array contains absolute heights in metres with no vertical compression.

| Independent comparison against IGN | Result |
|---|---:|
| Shared grid points checked | 628,849 |
| Median signed difference, Copernicus minus IGN | −0.244 m |
| Median absolute difference | 0.984 m |
| Median signed difference near the survey edge, 11.1–12 km along either axis | −0.288 m |
| Height correlation | 0.99913 |

The full elevation range is 114.00–1,625.19 m. A southwest sector sample reaches 1,428.23 m at 29.42 km, grid bearing 212.35°. The west sector reaches 951.60 m at 22.45 km, grid bearing 263.03°. These are data checks. Visibility in flight also depends on view height, nearer ridges, mesh simplification and fog. At the depot the coarse surface reads 167.14 m, above the local 159.33 m IGN terrain sample. Keep the IGN ground as the local datum.

## Reproduction and sources

Run `python -B -X utf8 flight60/build/02b-real/lyon/outer62.py` on the build PC. The six [public GLO-30 source tiles](https://registry.opendata.aws/copernicus-dem/) cover N45 and N46 paired with E003, E004 and E005. Exact public addresses and SHA-256 hashes are in the private `Work02c/PhotoBank/France/GLO30/tiles.json` manifest. The original GeoTIFFs stay in that local directory. Only the derived data feeds the terrain generator.

The saved `Work02c/Outer/grigny/outer62.npy` is little-endian float32. SHA-256 is `da777f38ed214b9c124c02bb9d7f79597aff191b68ba2c1e3ba80714c5994001`.

## Notice for the modified elevation data

produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved

The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM-30.

The [Copernicus WorldDEM-30 licence](https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf) governs the source data.
