# La Rotonde · Imagery and elevation

**IGN · Géoplateforme, France · 19 December 2026.** Modified public aerial imagery and LiDAR HD products. [Licence Ouverte 2.0](https://www.data.gouv.fr/pages/legal/licences/etalab-2-0). The source date here is the retrieval date. Capture dates vary by layer.

The source is the [Badan railway depot in Grigny-sur-Rhône near Lyon](https://www.visiterlyon.com/decouvrir/sites-et-monuments/sites-et-monuments-remarquables/la-rotonde-centre-de-triage-ferroviaire). The local landmark and the game's scanned roundhouse determine this choice. The nearby river is the Rhône. The practice yard and its industrial layout remain fictional.

The [IGN WMS service](https://data.geopf.fr/wms-r?SERVICE=WMS&REQUEST=GetCapabilities) supplied every raster. Each uses Lambert-93 (EPSG:2154), center 839391 E, 6501971 N, rows north to south, columns west to east. A pixel on the north side of the image corresponds to negative solver Z.

| Layer | Use |
|---|---|
| `ORTHOIMAGERY.ORTHOPHOTOS` | Sixteen contiguous 2,560² source tiles for the inner 10 km square at 0.977 m/pixel. The game uses one 8,192² image at 1.221 m/pixel and a 4,096² outer image at 5.859 m/pixel across 24 km. |
| `IGNF_LIDAR-HD_MNT_ELEVATION.ELEVATIONGRIDCOVERAGE.LAMB93` | [Bare terrain](https://cartes.gouv.fr/telechargement/IGNF_MNT-LIDAR-HD) in metres. The center sample was 159.33 m. |
| `IGNF_LIDAR-HD_MNH_ELEVATION.ELEVATIONGRIDCOVERAGE.LAMB93` | [Height above terrain](https://cartes.gouv.fr/telechargement/IGNF_MNH-LIDAR-HD). The height grids have 4,097² endpoint-inclusive samples over the 24 km square. |
| `IGNF_LIDAR-HD_CLASS` | The IGN class raster distinguishes vegetation and buildings. Sampled vegetation above 1.25 m and buildings above 1.75 m, capped at 36 m and 60 m. Low, unclassified river returns and mapped water below 154 m define a filtered water mask. |

The [IGN product announcement](https://cartes.gouv.fr/aide/fr/partenaires/ign/generalites-ign/actualites/2025-03-lidarhd-et-produits-derives/) explains the derived height models. The practice yard blends into the measured elevation over approximately 205–430 m. The outer mesh uses the surveyed heights beyond the transition, with a 650 m blend into [Copernicus GLO-30](grigny-outer.md) along the edges of the 24 km square. The 150 simplified building footprints, class masks, grading, vegetation and shoreline are approximations. Downsampling to the 8K texture budget leaves a 0.221 m/pixel shortfall against the requested 1 m threshold near the 5 km radius.

The raw raster archive, exact request URLs, checksums and data preparation script are retained locally under `V6Lab/Work02c/PhotoBank/France`. The game uses derived material textures and relief. No raw data is included here.

## Geometry check before replacement

The flight collision file contains 1,698,501 triangles. SHA-256 is `9f4534d23eb99a3420b3c280ab41dffa7b650529014564823fc5bdc37b8bf47c`. No exterior triangle of the original mountain mesh matched any collision face at 1 mm precision. The only collision surfaces past 175 m are flat apron surfaces at −0.04 and −0.38 m, ending at 195 m. The mixed mesh has 4,476 roof faces inside 49.2 m and 9,216 distant faces starting beyond 168.94 m. The editor pass masks that gap on private material copies, keeps the 158 m practice area and hides the old valley decoration that would otherwise float.

The editor log confirmed the two replacement material bindings after a map reload, all 24 legacy valley components hidden and the collision hash unchanged. The original Unreal collision flags were preserved. The aircraft solver uses the separate flight triangle stream, which contains none of the legacy valley decoration.
