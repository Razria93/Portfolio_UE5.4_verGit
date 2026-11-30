# Annihilator attack content

The P09 source adds ordered close-quarters openers and a distinct approach attack. Enemy defaults retain the original opener when the new fields are empty. On the final SciFi boss, the close-quarters order is 0, 100, 101, 104 and the action cooldown is 5.5 seconds. The approach uses row 103 from 330–465 cm, with line of sight, a clear navigation path and a maximum facing error of five degrees.

For a checkout used with the verified local content snapshot, obtain the `local-feature-bundle` for P09 from the project operator and run the installer from the project directory. The bundle includes the five authored montages and dependencies. The final level will supply the actor-level combat settings.

```powershell
./Scripts/Release/Restore-StellarContent.ps1 -BundleRoot '<local P09 bundle>' -ManifestPath ./Scripts/Release/boss-patterns-content-hashes.json
```

The same command with `-VerifyOnly` checks the source hashes and whether each path is already installed. The 100 and 101 rows use a yellow guard warning, disallow normal guard, and retain parry and dodge. The 101 montage plays at 1× and preserves five collision windows.
