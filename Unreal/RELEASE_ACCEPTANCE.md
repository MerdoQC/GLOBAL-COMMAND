# Global Command 0.1.0 release acceptance
This is a release gate, not a claim that the game has passed testing.
Record build commit, GPU, driver, resolution, preset and log paths.

| Test | Expected result | Status |
|---|---|---|
| Static source and audio checks | GitHub preflight succeeds | Passed at 7bcb0a1 |
| UE editor build | No compiler or UHT errors | Pending |
| Automation suite | All GlobalCommand tests pass | Pending |
| Normal campaign | Country selection, day advance and trade work | Pending |
| Save round trip | Day, balances and relations preserved | Pending |
| Aetheria | Commands and separate save; normal campaign unchanged | Pending |
| Hangar | Six model selections, zoom, rotation | Pending |
| Flight | Free flight, gates, orbs, rival and abstract contest | Pending |
| Sea | Free sailing, docking, regatta and abstract contest | Pending |
| Ground | Delivery, trial, rally and zone contest | Pending |
| Repeated arena transitions | Enter and exit each arena five times without crash | Pending |
| Audio | Loops and cues audible, stop on arena exit | Pending |
| Performance | Record actual FPS and frame times per arena | Pending |
| Shipping package | Launch without editor | Pending |
| Installer | Install, launch, update, uninstall; preserve saves | Pending |

Known limitations: geometric fallback models, cosmetic weather rather than physical weather, prototype visual effects, no verified Unreal build yet. Older Godot Windows workflow is not evidence of an Unreal build.
