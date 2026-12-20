# Polygon selection voices and Classic Co-op ally settings (#21)

## Polygon selection voices

The port copied the base fighters' menu motions to the original 12 Polygons.
Those motions trigger some voices through the generic FGM event. It bypasses
the fighter's voice flag, so Polygon Fox said “Hey” and Polygon Luigi played
his dizzy voice. The Remix source strips or replaces noisy menu scripts under
`Character.asm`'s `polygon_victory` scope, `MLuigi/MLuigi.asm` and `NYoungLink/NYoungLink.asm`.

The first fix filtered a range of sound IDs during selection. That left the
victory scripts in VS results untouched. At roster load, `ftPortPatchPolygonMenuScripts`
now changes only the command pointer of each affected menu row after copying
the base motions. It preserves the animation and flags. It iterates the actual
row count so the 14-row Polygon Luigi array never receives an out-of-bounds
write to index 14. The shared sound interpreter follows its original path.

Linux verification compared 25 source edits against the rule across 1,782
fighter/action combinations. The compiled commands matched Luigi's `VICTORY_1`,
Young Link's `VICTORY_POSE_2` and `NNESS_WIN2` word for word. In VS select,
Polygon Fox and Luigi both played the announcer (774) and neither played the
base voice. Regular Fox played 365 once and regular Luigi played 421 twice.
Both Luigis played six footsteps (43). In VS results, Polygon Luigi's first
pose kept all six footsteps, Polygon Link's second played 259 and 264, and
Polygon Ness's third completed without a voice. GDB selected the variants
and victory poses and logged sound calls. The 1P stage 12 run entered the
Polygon Team intro through scene 52, created all ten opponents and reached
battle. Starting scene 14 directly skips player setup and crashes before
the poses load. Other rows were checked by rule.

## Classic Co-op ally settings

The guard used by the Bonus and 1P Game modes treated every CPU slot as a
game-assigned fighter. That discarded the settings of the CPU ally the player
had selected, including size, visibility and starting item.

The guard now recognizes the chosen ally's controller port while Classic Co-op
is active. The CPU occupying that port keeps its options as long as it is an
ally. Game-assigned enemies and CPU allies keep the default behavior.

The macOS smoke test started Classic Co-op through the 1P menu and loaded
stage 1 with Mario, a CPU Donkey Kong ally, and Link as the enemy. A headless
test linked the match-side reader and checked that size, visibility, starting
item, and player tag reach the selected ally. It also checked the enemy and
solo cases. The previous reader failed on the selected ally.
