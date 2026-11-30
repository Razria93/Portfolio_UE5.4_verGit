# Q Rush content

The final SciFi placement uses the `M_GroundDash_Targeted_Stellar` source row and `M_GroundDash_Targeted_Stellar_SciFiRush` presentation montage. The launch and hit waves use the Movement VFX package. The four limb tails, contact wrap and focus use the materials listed in the manifest. The final placement also configures the shared first-R focus material.

From the project directory, install the verified local bundle supplied by the project operator.

```powershell
./Scripts/Release/Restore-StellarContent.ps1 -BundleRoot '<local P10 bundle>' -ManifestPath ./Scripts/Release/q-rush-content-hashes.json
```

Pass `-VerifyOnly` to check the bundle and installed versions.
