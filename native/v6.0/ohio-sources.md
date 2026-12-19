# Meridian Garage · Toledo landscape credits

RedLine FPV adapts public-domain aerial photography and elevation data from the Toledo area in Ohio. The garage, practice area and skyline are fictional. Data retrieved 19 December 2026.

| Source | How the game uses it |
|---|---|
| USDA Farm Production and Conservation, [2021 National Agriculture Imagery Program](https://imagery.geoplatform.gov/iipp/rest/services/NAIP/NAIP2021_CONUS/ImageServer). Served by the U.S. Forest Service Geospatial Technology and Applications Center and DOI GeoPlatform. [USDA public-domain statement](https://www.usda.gov/sites/default/files/documents/3_10_10_Coppess_Admin_FSA_House_Ag.pdf#page=11) | We joined, resampled and color-graded aerial photographs. Red and near-infrared bands help distinguish trees from roofs. Green and near-infrared bands identify larger water bodies for the water material. |
| U.S. Geological Survey, [The National Map, 3D Elevation Program (3DEP)](https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer). [USGS public-domain guidance](https://data.usgs.gov/datacatalog/data/USGS%3A77ae0551-c61e-4979-aedd-d797abdcde0e) | We sampled bare-earth heights at 10 m intervals over a 20.48 km square and blended the relief into the practice area. |
| USGS and Woolpert, [2016 Lower Maumee lidar](https://www.fisheries.noaa.gov/inport/item/59151), distributed by NOAA Office for Coastal Management. [Point cloud archive](https://noaa-nos-coastal-lidar-pds.s3.amazonaws.com/laz/geoid18/9073/index.html) | We measured surface height above ground using 16 tiles and 44.9 million laser returns. Aerial color, infrared and surface roughness help separate tree cover from approximate rooftop blocks. |

The scene is centered at 41.614° N, 83.686° W. The inner image spans 8.192 km at 1 m per pixel. The outer image spans 20.48 km at 5 m per pixel. Detail therefore drops before the 5 km target. The measured tree and roof layer spans 4.6 km at 5 m spacing. The revised outer mesh includes 351 building groups with 624 roof sections matched to height returns and aerial color. Outside the lidar square only the landscape and approximate tree cover remain. The existing playable foreground buildings are separate.

The surveys were captured in different years. Buildings, vegetation, water boundaries and grades may differ from current conditions. The source agencies and contractors bear no responsibility for our edits or interpretations.
