# Chameleon camouflage in the original (RST-7999)

Addresses refer to the Nvidia build of `StarshipTroopers.exe` (base `0x400000`). The findings come from static analysis. Mission 12, *Invisible Fist*, has an ambush near the first ammo dump that can be used to check the behavior in play. [NightSolo's walkthrough](https://www.nightsolo.net/games/stta/Walkthrough.pdf)

## 1. When it hides

The chameleon starts at 100% visibility (`0x4429a3`). On each visual update, `0x4427b0` measures movement from the current and previous position and passes the speed to the camouflage update at `0x443300`. The update uses the bug's current action state and actual movement.

| Action without Sense Bug | Visibility |
|---|---|
| Standing still in the normal locomotion state (1) | Falls by 10 percentage points per second to zero. A fully visible, stationary bug takes 10 seconds to disappear. |
| Moving in state 1 | Rises by 30 points/s up to 80%. With the stealth movement flag (`+0x5c`, bit `0x10`) or the transition flag (`+0x154`, low bit), it rises by 10 points/s up to 20%. These limits stop the rise. The bug keeps its current visibility if it is already above the limit. |
| Active approach (state 2), attack (state 4) and other states outside normal locomotion | Rises by 40 points/s up to 100%, so full exposure from zero takes 2.5 seconds if the state persists. |
| Hit reaction | Damage reaches the bug as message `0x219` from `0x4a5280`. The handler at `0x43db70` can put it into state 9 or 10, which plays knockback and uses the same 40 points/s reveal. A hit that leaves it in state 1 does not start a separate reveal timer. |

The rates and limits are at `0x443300` and `0x443500`. Ambush movement sets the stealth flag at `0x436c60` and `0x438210`. The animation chooser at `0x443630` sets the transition bit when entering stealth walk. Event 13 at `0x4425b0` clears it and restores the pending action state. The same callback advances the attack animation and sends `0x21b` from its strike events.

## 2. Drawing and fade

The visibility value is a percentage. `0x4433f6` scales it by the separate unit fade at `+0x130` and writes model alpha in the 0–255 range. At 100% unit fade, stealth movement from zero gives at most 20% opacity (alpha 51) and ordinary movement from zero gives at most 80% (alpha 204). At zero visibility, `0x443300` hides the model, clears the unit's `0x400000` flag and removes its shadow entry. Positive visibility restores those. The fade uses averaged frame seconds (`0x533f10`).

## 3. Soldiers, direct clicks and the tactical map

- **Automatic targeting.** A soldier can acquire a partly visible chameleon within the soldier's sight radius multiplied by the chameleon's sight factor. The soldier compares squared distance against the squared reduced range at `0x423260`. Message `0x250` returns the factor at `+0xd8` (`0x432824)). Outside Sense Bug, it equals visibility divided by 100. At zero, a normal automatic scan cannot acquire it. Once acquired, firing still depends on the usual weapon and line-of-sight checks. This describes acquisition. The lifetime of an already-issued attack order after the bug disappears is unverified.
- **Direct click.** The normal unit picker (`0x47dab0`, test at `0x47dbac`) accepts the chameleon with the `0x400000` flag and rejects it without that flag. There is no second opacity threshold. The Attack command's search within 5 m of a ground click requires the same flag (`0x4aa983`, `0x4a6e40`). The separate scenery-ray fallback in `0x47dce0` was not verified in play.
- **Tactical map.** Full camouflage does not itself suppress the unit dot. The large and small map callbacks (`0x4f7380` and `0x4f7aa0`) use the map's display options, the unit's team visibility mask at `+0x40` and ordinary unit flags, without testing the camouflage value, the `0x400000` click flag or the psychic timer. The grid collector at `0x497ac0` can mark an in-range object seen by a team without consulting its camouflage factor. A fully hidden bug can therefore still qualify for a dot. Sense Bug does not add a special map mark for a chameleon.

## 4. What reveals it and for how long

- **Sense Bug.** The psychic sends `0x22c` to an opposing chameleon strictly within 200 m in 3D (`0x41b4e0`, squared limit at `0x55c3cc`). The duration sent is psychic energy minus the species' PSI, truncated to an integer. The shipped chameleon row (type 15 in `units/st_db_attr.txt`) has PSI 15. The bug adds the message value to its reveal timer at `+0x11c` and sets bit `0x1000000` at `+0x58` (`0x43241f`). Repeated casts add time. The receiver widens the message value as unsigned, so whether a negative energy-minus-PSI value can reach it is an open edge case.
- **While sensed.** Visibility rises by 40 points/s while below 50%. From fully hidden it takes about 1.25 seconds to get to half opacity. The final step can overshoot 50%, and a bug already above 50% keeps the higher value. This branch takes precedence even during attack or knockback and leaves the sight factor at the value it had before the cast. A bug sensed from complete concealment thus regains the model and normal click flag on its first positive update while automatic target acquisition remains blocked by the zero sight factor. The timer subtracts averaged frame seconds and clears the effect once it goes below zero (`0x43d7e0`). Normal visibility and sight-factor updates then resume from the current value.
- **Proximity and attack.** Merely approaching it has no reveal radius in `0x443300`. The ambush AI at `0x436b20` can switch it to the active approach or to the attack state when a target is in reach (`0x43d500`). Those states, and a hit that triggers knockback, reveal it at the ordinary 40 points/s for as long as the state lasts. The animation callback returns it to its pending action state. When stationary again in state 1, it fades from its current value at 10 points/s.
