# Energy tariff

A Tessera tile that plots electricity price forecasts from a Home Assistant sensor. Choose the sensor in the tile
inspector; the plugin does not depend on a particular tariff provider or make network requests.

## Expected sensor data

The tile reads the sensor's `prices` attribute. It must be a list of objects with a `time` and numeric `value`, for
example:

```yaml
prices:
  - time: "2026-12-22T00:00:00+01:00"
    value: 0.34
  - time: "2026-12-22T01:00:00+01:00"
    value: 0.31
```

The chart plots values in list order and scales its vertical range to the available prices. `time` is currently part
of the expected data shape but is not yet used to space points by elapsed time or draw time labels. The sensor selector
is generic across Home Assistant providers that expose this shape. Prices are assumed to be in EUR/kW.

## Set up

1. Add the plugin to a screen in Tessera and build the screen.
2. In Layout, add **Price graph** from the Plugins group.
3. Open its inspector and choose the Home Assistant sensor that exposes the price lists.
