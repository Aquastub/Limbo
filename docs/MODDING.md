# Limbo modding

Limbo's mod format is designed for the OT6.5 client build
`2252016-3240987`. Mods extend the local game installation; they do not replace
the original game files or change server-owned progression data.

## Status

This document and the manifest schema define the first modding-framework
contract. They do **not** mean that runtime PAK mounting, cross-version asset
conversion, weapon registration, or map travel are implemented yet.

## Directory layout

Place each installed mod in its own directory:

```text
Limbo/
  Mods/
    example-mod/
      mod.json
      Content/
        Paks/
        Assets/
```

A mod is discovered by its `mod.json`. Paths in the manifest are relative to
the mod directory. A mod must not write into the original Fortnite content
directory.

## Manifest

See [mod.schema.json](mod.schema.json) for the machine-readable schema.
Every mod declares a unique ID, semantic version, target OT6.5 build, and one or
more content entries. Content entries are explicitly typed as `weapon`,
`map`, or `cosmetic`.

- **Weapon entries** identify an OT6.5 base item definition and the asset
  package containing the adapted weapon. A later-version weapon must be
  adapted to OT6.5's item, animation, firing, projectile, and gameplay-effect
  contracts; copying a newer asset alone is not sufficient.
- **Map entries** identify an Unreal world asset and its package container.
  All referenced packages and required dependencies must be included.
- **Cosmetic entries** identify the OT6.5-compatible cosmetic asset and its
  required dependencies.

## Compatibility and load order

The initial supported target is exactly OT6.5 build `2252016-3240987`.
A future loader should validate all manifests before mounting any content,
resolve dependencies, reject dependency cycles and duplicate IDs, then mount
containers in deterministic priority order. It should keep a registry of
mounted packages and expose a clear reason when a mod is incompatible.

Cross-version content must be marked as adapted; the loader must not claim that
a package from a later Fortnite build is compatible merely because its file
extension is `.pak`.

## Safety boundaries

The initial format intentionally has no arbitrary DLL, native plugin, or script
execution field. Mods are data/content packages. The loader should reject
absolute paths, parent-directory traversal, unknown manifest fields that affect
loading, missing files, and hashes that do not match. Server gameplay and
profile mutations remain authoritative on the backend.

## Planned implementation order

1. Manifest discovery, parsing, validation, and dependency resolution.
2. Read-only mod inventory/diagnostics command.
3. OT6.5 package mounting and clean unmount/restart behavior.
4. Weapon content registration and OT6.5 base-item mapping.
5. Custom map registration, dependency checks, and travel.
6. Mod manager UI and enable/disable/priority controls.

The first validation fixtures should be the Manor maps from `Maps.zip` and
the weapon assets from `Weapons.zip`. Their actual package contents and
dependencies must be inspected before declaring any of them loadable.
