# Build the V3 industrial yard

The [release content](../docs/BUILD.md) includes the finished map. Rebuild it only to change the raw geometry, scan, paint or collisions. Use an empty project content folder for regeneration and keep any edited assets in a separate copy.

1. Follow [the scan instructions](../finish/README.md) to obtain the credited CC BY 4.0 Grigny scan and generate `../scan.mask`. Stop after the `python refine/clean.py` command. Use the same dependencies and browser.
2. At the repository root run the commands below. The mask depends on exact GLB triangle order.

```sh
node flight30/export.mjs ../grigny.glb native/v3.0 ../scan.mask
python flight30/collision.py native/v3.0
node flight30/make-paint.mjs native/v3.0
```

3. Follow [the steel and import instructions](../docs/BUILD.md) for V3. The import replaces the placeholder artwork with seventeen weathered layers. The editors share one world-space material for water stains and mineral wear. Use the full import sequence to match the released map.

The scanned turntable and apron sit within a reconstructed dome. The adjoining yard, service roads and workshops are fictional. The collision export skips transparent paint and distant scenery. See [flight checks](../docs/Flight-checks.csv), [native tests](../native/v3.0/Tests) and [asset credits](../native/v3.0/CREDITS.txt).
