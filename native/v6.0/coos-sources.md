# Corvid Point · photographic background credits

Corvid is a fictional North Sea industrial site. The underlying landforms and woodland photography are from southern Oregon. Flights, buildings and obstacles are fictional. The aerial data supply land cover and scale.

## Aerial photography

USDA Farm Production and Conservation Business Center, National Agriculture Imagery Program, 2020, via [Oregon Explorer](https://imagery.oregonexplorer.info/arcgis/rest/services/NAIP_2020/NAIP_2020_WM/ImageServer). [USDA public-domain statement](https://www.usda.gov/sites/default/files/documents/3_10_10_Coppess_Admin_FSA_House_Ag.pdf#page=11). Retrieved December 19, 2026. The original exports stay separate from the game. All four imported images are 4,096 pixels square. The resolution column describes the exported grid.

| Texture | Lower left in NAD83 UTM 10N | Extent | Spacing |
|---|---|---|---|
| CoosOR20 | 405944, 4800090 | 2016 m | 0.49 m |
| DistantOR20 | 394000, 4781000 | 40960 m | 10 m |
| RidgeOR20 | 419100, 4784500 | 2500 m | 0.61 m |
| MosaicOR20 | 435000, 4808000 | 2500 m | 0.61 m |

The local survey texture follows the same mirror, quadrant rotation, diagonal fade and far-crop transformations as the 2019 bare-earth terrain. The geometry is graded around the quays. Supplementary woodland covers steep banks, the artificial transition and gaps in coverage. The distant image uses an approximate projected offset for the shifted inland terrain. The transfer to the coarser image starts at 3.29 km. The 1 m target is therefore not maintained to 5 km. The map is unsuitable for navigation.

The shader compresses highlights, softens existing shadow contrast and grades open areas toward olive and brown. The shore varies by height and surface noise. The port buildings use [Rough Plaster Brick 02](https://polyhaven.com/a/rough_plaster_brick_02), [Rough Plaster Broken](https://polyhaven.com/a/rough_plaster_broken) and [Red Slate Roof Tiles 01](https://polyhaven.com/a/red_slate_roof_tiles_01) from Poly Haven under [CC0](https://polyhaven.com/license). The sky uses [Kloofendal 38d Partly Cloudy Pure Sky](https://polyhaven.com/a/kloofendal_38d_partly_cloudy_puresky), also CC0. The lower sky samples the haze above the horizon. Height fog and blended surface haze supply atmospheric perspective. The sky is shared. Midday lighting is an artistic fit.

## Extended relief

[USGS 3DEP](https://data.usgs.gov/datacatalog/data/USGS%3A77ae0551-c61e-4979-aedd-d797abdcde0e) supplies the local one-metre relief. See the [canopy sources](coos-heights.md) for Oregon DOGAMI and NOAA. We suppressed the separate round crowns, intersected measured heights with the photographic forest mask and projected continuous low-detail canopy surfaces in the middle distance. The sources are from different survey years. The edges and heights are estimates. Isolated trees and individual buildings are not surveyed replicas.

The outer horizon uses [Copernicus DEM GLO-90](https://registry.opendata.aws/copernicus-dem/), 42–44° N, 125–123° W, sampled on a 150 m grid. This supplements the GLO-30 base, fades in between 17 and 21 km, and extends beyond 60 km on the inland sides. The ocean is kept open.

produced using Copernicus WorldDEM-90 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved

The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM-90. [Copernicus terms and attribution](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM).
