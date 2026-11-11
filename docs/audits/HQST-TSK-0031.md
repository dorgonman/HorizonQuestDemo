# HQST-TSK-0031: Unreal Engine 5.9 upgrade

## Scope

The existing Demo and HorizonQuest checkouts use `dev/5.9`. Project and mobile display
versions target 5.9.0; project, Sonar and mobile counters remain 192, and the plugin's
numeric version remains 99. Automation imports generated engine properties, derives the
installation root from `EngineDir`, and detects installed builds. Existing suite budgets,
coverage startup allowances and Editor role selection are preserved.

The shared map-test fixture now observes the requested Game/PIE world when editor PIE
initialization emits no `PostLoadMapWithWorld` event. Generation checks cancel stale
callbacks; injected-hook coverage rejects unrelated and Editor worlds. Teaching tests
start and end only their own PIE sessions. The missing-node test permits its exact
diagnostic to be absent because another test can consume the source location's
once-per-process ensure. Runtime quest and flag behavior and binary assets are unchanged.
The obsolete iOS and Android configuration values use supported `IOS_17` and
`SensorLandscape` enums.

The original dirty cache fixes and three test files matched published commit
`442686b9722a3e49a0ef75ea388011771f68d92e`; current main's newer fixtures replaced those
duplicates. Local recovery branches preserve detached Demo `5823174` and plugin `7227780`.
Build/Base remains at the parent-recorded `79e7bb4c83d634f50afd2507e2b79d1e5053edc4`.

## Validation

Validated on 2026-11-11 with installed UE 5.9, Win64 Development, using the existing
Pixi entrypoints. Set `UNREAL_ENGINE_ROOT` to the installation root and
`KANOBUILD_PROJECT_ROOT` to the existing checkout before running:

```sh
pixi run --manifest-path Build/Base/pixi.toml build-win64-editor-development
KANOBUILD_GAUNTLET_TEST_SUITE=unit_fixture pixi run --manifest-path Build/Base/pixi.toml run-win64-editor-gauntlet-test-no-coverage
KANOBUILD_GAUNTLET_TEST_SUITE=ci pixi run --manifest-path Build/Base/pixi.toml run-win64-editor-gauntlet-test-no-coverage
pixi run --manifest-path Build/Base/pixi.toml build-win64-standalone-development
```

| Check | Result |
| --- | --- |
| Project generation | Exit 0 |
| Final Editor rebuild | Exit 0, 35.50 seconds |
| Focused map-fixture suite | 8 clean passes, exit 0, 77.55 seconds |
| Full required CI suite, 900-second budget | 162 executed: 140 clean, 22 with warnings, zero failures/skips/in-process; exit 0, 127.51 seconds |
| Required-filter evidence | 155 selected-filter matches |
| Development package and toolchain guards | Exit 0, 163.55 seconds |
| Cook | 703 packages, zero errors, 17 warnings |
| Static checks | JSON/XML and platform-enum assertions, routing contract, both repository diff checks passed |

Local evidence is retained under `Intermediate/q59`: `editor-final.log`,
`tests-fixture.log`, `tests-final.log`, `package-final.log`, `r2`, `r3/Result/index.json`,
`warnings-final.json`, `cook-warnings-final.json`, and `artifact-hashes.json`. The original
failed run remains in `r1`. The preliminary shared synthetic routing run was interrupted
before aligning Build/Base and is not counted as a pass.

The archive is
`Intermediate/BuildArtifacts/BuildPackage/Win64/dev-5.9/5.9.0.192.306/Development/Standalone`.
Rebuilt, staged and archived executables share SHA-256
`dab03cf6d18352e73901ba65d7e354dcdecb9bc107ef410a3e0ce052b3e1dab5`.

## Limits and retained warnings

The 22 automation warning cases contain 287 events: 156 lighting-cache, 70 network/package,
44 audio, 12 quest, four data-table and one handled-ensure event. The 17 cook warnings are
12 lighting-cache, two missing Player-channel, two legacy enum and one old-skeleton warning.
The legacy enum and skeleton warnings leave deterministic cooking unverified. Assets were
not resaved and warnings were not suppressed. Non-Win64 platforms and Shipping packages
were not validated.

Private nested CI repositories, generated `Build/Windows` output and the small untracked
Build/Base test fixture remain outside these commits. The temporary fixture cleanup was
blocked by automatic execution policy and was not retried through another program.
