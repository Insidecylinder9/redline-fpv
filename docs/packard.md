# Packard Plant · Detroit

Practice at the East Grand Boulevard crossing before the enclosed bridge collapsed. [USGS 3DEP laser data](https://data.usgs.gov/datacatalog/data/USGS%3Ab7e353d2-325f-4fc6-8d95-01254705638a) from April 2017 provides the roof envelopes. We reconstructed the interior columns, damage, gaps and paint. Photographs served as visual references.

The compact [survey geometry](../sim/packard-data.mjs), [interior](../sim/packard.mjs) and [street](../sim/packard-street.mjs) are shared with the offline browser game. The Windows edition uses the cooked Unreal version of the same layout. Daylight and the two rendering systems produce different images.

## Regenerate the intermediate scene

After `npm ci`, use the following commands with Edge installed. Set the environment variable `BROWSER` to `chrome` to use Chrome. Run from the repository root.

```sh
node tools/export-flight.mjs
node tools/unreal-export.mjs
node tools/unreal-asset-check.mjs
```

These commands write `native/v1.0/Content/FlightData` and `native/v1.0/Exchange` for all five sites. The original map import script is [build_spots.py](../native/v1.0/Editor/build_spots.py). For a normal build use the prepared [editable content](BUILD.md) instead.
