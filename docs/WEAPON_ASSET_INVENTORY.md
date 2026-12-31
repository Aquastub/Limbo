# Weapon asset inventory

This inventory records the Storm Scout assets supplied in
`WeaponShitSomething.zip`. It is an asset inventory only: it does not claim
that the weapon is registered or playable in the OT6.5 runtime.

## Storm Scout sniper

| Archive path | Size (bytes) | SHA-256 |
|---|---:|---|
| `SK_Storm_Scout_Sniper.uemodel` | 155980 | `c5e1b90534dd1c5604215b3e0457009238da30cb47e4e4f1008e51c2a05a90ae` |
| `T_Storm_Scout_Sniper_D.png` | 209329 | `b9791b9bfea1823e45b704b44d7bdc60d726f37433f07b1dac373df6ecfae649` |
| `T_Storm_Scout_Sniper_E.png` | 91059 | `1525f6764667cdf5651471fb5e0da4edc0bcfae95a8ef0c639a90cc834546103` |
| `T_Storm_Scout_Sniper_N.png` | 364218 | `b3f03dcb1471feeb6ec03647d1fd3236c57ec14c55922639ac65d4c1c451d649` |
| `T_Storm_Scout_Sniper_S.png` | 209580 | `4767ccc0deb53764cdd475a0be358392f47b97e7b046bb07d01d981d0d0a426c` |
| `T_Storm_Tracker_Sniper_CM.png` | 306821 | `5329a31d98bc323ad9dcfb3da2a6cb958e16a12f3d1be10b7604ac5e9e381e7b` |

The four `T_Storm_Scout_Sniper_*` maps are the supplied material texture
set (D/E/N/S). The archive also includes `T_Storm_Tracker_Sniper_CM.png`;
its exact material role is not established by the filename alone.

## Integration status and missing data

- The supplied archive establishes the model and texture files listed above.
- It does not contain a Storm Scout `FortWeaponRangedItemDefinition` JSON
  definition in the archive listing.
- The weapon's OT6.5 base item definition, weapon actor class, stat row,
  firing ability, ammo data, projectile/hit effects, animation dependencies,
  icon assets, and package dependencies therefore remain unverified.
- Do not register the model as a functional weapon until those references are
  identified and the model/material package is confirmed compatible with the
  OT6.5 build `2252016-3240987`.

The previously supplied Storm King's Wrath definition remains a separate
weapon entry. Storm Scout should be added as its own weapon entry once its
definition and runtime dependencies are verified.
