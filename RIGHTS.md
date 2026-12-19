# Code and asset rights

The [MIT license](LICENSE) covers original RedLine FPV code in this project, including the C++ flight model, radio integration, game UI, JavaScript simulator and procedural level tools. Keep the copyright and license notice with copies or substantial portions. Commercial use and forks are allowed. The license does not grant trademark rights or imply endorsement.

The Windows builds contain independently licensed components. Read [the player agreement](docs/PLAYER-TERMS.txt) before using the Windows game. The Unreal Engine runtime is distributed only as an integrated part of the game. Obtain Unreal Engine separately from [Epic](https://www.unrealengine.com/eula/unreal) to build the native projects. No Epic engine source, editor, developer tools or installation credentials are part of this repository.

## V6 sources and credits

The [V6 credits](native/v6.0/CREDITS.txt) and [runtime notices](native/v6.0/RUNTIME-NOTICES.txt) accompany the Windows build. The credits also apply to the screenshots and scripted preview. Site layouts combine original geometry and modified public data. They do not document safe or legal access to real sites.

- **La Rotonde** uses the credited scan below along with [IGN imagery and lidar](native/v6.0/grigny-sources.md) and [modified distant elevation data](native/v6.0/grigny-outer.md).
- **Meridian Garage** uses [USDA NAIP and USGS Lower Maumee data](native/v6.0/ohio-sources.md).
- **Corvid Point** uses [Oregon imagery](native/v6.0/coos-sources.md), [DOGAMI lidar and USGS terrain](native/v6.0/coos-heights.md), [surface credits and Copernicus notices](native/v6.0/GRAPHICS-CREDITS.md) and [sky lighting](native/v6.0/sky.md).

## Maps, textures and previews

V5 revises the Grigny materials and adds workshop geometry, distant scenery and synthesized audio. The [V5 credits](native/v5.0/CREDITS.txt) cover the level, preview stills and flight film.

- The Grigny turntable uses [Photogrammetry – SNCF trains roundhouse, Grigny](https://sketchfab.com/3d-models/photogrammetry-sncf-trains-roundhouse-grigny-bae49f85e82445e0b839da9124b5438b) by [David SEVE (hbvr)](https://sketchfab.com/hbvr) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The La Rotonde editions transform, scale and relight the scan, generate collisions and add a reconstructed hall. Version 2.1 also removes detached geometry and blends the apron into new flooring. V3 incorporates the 2.2 development work on the slab, texture alignment, pit lining and cab trim. V3 adds fictional exterior factories, gantries, rail stock and original graffiti. The [V3 credits](native/v3.0/CREDITS.txt) describe the scan changes and wider reconstruction. The same credit applies to the Grigny screenshots here. Preserve attribution, source, license and change notices. This license does not necessarily cover every depicted marking. No endorsement is implied.
- Packard roof data comes from the [USGS 3D Elevation Program](https://catalog.data.gov/dataset/lidar-point-cloud-usgs-national-map-3dep-downloadable-data-collection), public domain. Buildings and practice lines are interpretations.
- [Poly Haven](https://polyhaven.com/license) surface maps are CC0. See [textures](data/assets.json), [surface maps](data/surface-maps.json) and [the V3 material notices](native/v3.0/THIRD-PARTY.txt).
- Three.js and the Barlow, Barlow Condensed and IBM Plex Mono fonts keep their respective MIT and SIL Open Font licenses. [Full browser notices](docs/THIRD-PARTY.txt) and additional native notices accompany the releases.

MIT does not relicense third-party work. The free playable releases are separate from the software license. Review the rights to any images, scans, names and brands you reuse before distributing a derivative.
