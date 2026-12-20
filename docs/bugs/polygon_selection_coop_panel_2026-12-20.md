# Polygon selection voices and Classic Co-op ally settings (#21)

## Polygon selection voices

The port copied the base fighters' menu motions to the original 12 Polygons.
Those motions trigger some voices through the generic FGM event. It bypasses
the fighter's voice flag, so Polygon Fox said “Hey” and Polygon Luigi played
his dizzy voice. The Remix source strips or replaces noisy menu scripts under
`Character.asm`'s `polygon_victory` scope and in `MLuigi.asm`.

The generic motion sound handler now skips legacy voices for those Polygons in
their character select poses. It still runs the animation scripts, plays their
sound effects and leaves the separate Polygon Team announcer call in place.

In macOS VS character select, the original build played Fox's voice (365) once
and Luigi's (421) twice. The corrected build played neither voice for the
Polygons. Both still played the announcer (774), the Polygon Luigi footsteps
(43), and the regular Luigi's two voice cues.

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
