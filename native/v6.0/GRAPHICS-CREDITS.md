# Corvid Point • graphics credits

The project retains the earlier site credits in CREDITS.txt and THIRD-PARTY.txt. All new procedural geometry and layer shaders are original work. No paid or account-gated asset is required for these layers.

The ground uses Poly Haven's [Concrete Floor Damaged 01](https://polyhaven.com/a/concrete_floor_damaged_01), [Chipped Concrete](https://polyhaven.com/a/chipped_concrete) and [Concrete Debris](https://polyhaven.com/a/concrete_debris) under [CC0](https://polyhaven.com/license). The original lighting includes [Kloofendal 38d Partly Cloudy Pure Sky](https://polyhaven.com/a/kloofendal_38d_partly_cloudy_puresky). Rust references use [Rusty Metal 04](https://polyhaven.com/a/rusty_metal_04) and [Rusty Iron 02](https://polyhaven.com/a/rusty_iron_02).

The banks and foliage use [Grass Path 2](https://polyhaven.com/a/grass_path_2) and the hills also use [Rocky Terrain 02](https://polyhaven.com/a/rocky_terrain_02), both [Poly Haven CC0](https://polyhaven.com/license). Their 1k diffuse JPEGs have SHA-256 hashes `7f30b163739435c11f500f3818c7bb4922bab5f2734cc9ba6dd36817f0c9a8ab` and `d570c10b1d5302f4fde9e0e94f4cbab0d5e112fc3fe2b3b91c38a98bd3ddaf4b` respectively.

## Flight controls

The RedLine C++ rate curves were written from the documented equations in normalized stick units. No Betaflight source was copied, compiled, linked or vendored into these changes. [Betaflight’s rate calculator documentation](https://betaflight.com/docs/wiki/guides/current/Rate-Calculator) is a mathematical reference. RedLine computes the positive half of each curve in double precision, applies direction and caps, and checks the result against an independent rational evaluator. The shipped controls stay under the project's original licence. The Unreal runtime and retained third-party material keep their individual licences.

The source of the near relief is the [public domain USGS 3DEP one-metre DEM](https://data.usgs.gov/datacatalog/data/USGS%3A77ae0551-c61e-4979-aedd-d797abdcde0e). See [terrain preparation](terrain-source.md) for both grids. No external photographs from the art review were incorporated into game textures.

## Legal notice for the modified distant terrain

produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved

The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM-30.

[WorldDEM-30 licence](https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf) · [Public data distribution](https://registry.opendata.aws/copernicus-dem/). The game contains a modified surface. Source DEMs remain separate from the game and the original code licence.
