# Noise Reduction Validation Demo

Minimal standalone HarmonyOS demo for validating the LIVE noise reduction flow.

## Structure

- `Index.ets`
  Single-file reference version.
- `entry/src/main/ets/pages/Index.ets`
  Page file used by the minimal app scaffold.
- `entry/src/main/ets/ability/MainAbility.ets`
  Minimal ability that loads the page and requests runtime permissions.
- `entry/src/main/module.json5`
  Minimal module configuration.
- `build-profile.json5`
  App-level build profile.
- `entry/build-profile.json5`
  Entry-level build profile.
- `hvigorfile.ts`
  App-level Hvigor entry.
- `hvigor/hvigor-config.json5`
  Hvigor config, aligned with the demo app layout.

## What it validates

- `SOURCE_TYPE_LIVE` support query
- Current LIVE capturer snapshot query
- Self LIVE capturer start/stop
- `getNoiseReductionMode`
- `setNoiseReductionMode`

## Important note

`EffectManager` noise reduction APIs are typically protected by system permission on the service side.
On a normal application build, query/set calls may fail with a permission error even if the page itself loads correctly.

## Build Layout

This demo now follows the same top-level layout style as `test/demo/audio_suite`:

- `AppScope/app.json5`
- `build-profile.json5`
- `hvigorfile.ts`
- `hvigor/hvigor-config.json5`
- `oh-package.json5`
- `entry/...`

That makes it easier to use as a direct reference when creating or integrating a standalone validation HAP.
