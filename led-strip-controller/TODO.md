## IDEAS to explore
- start grouping animations into background [e.g. fading lines, lines, etc], slow [e.g. slow pulse], high intensity pre-drop [e.g. strobe, random blink with increasing intensity], post drop [?]
    - this will be the main control panel layout logic, note: not set in stone, may change often and same animation used in different context 
    - off
    - uncategorized
        full strip, full strip blink
    - background
        moving line, oscilating line, fading lines, center fades, 
    - slow
        full strip pulse
    - high intensity pre-drop
        blinking segments (alternating), random flash pixels, random flash segments
    - high intensity post-drop
        blinking moving line, blinking segments (moving),

- setup an extended controller with IR remote + basic 8x8 led screen (to select group and a specific animation/variation by number)
- "reset beat" button - reset current animation beat to now (especially useful for syncing slow animation to slow beat manually)
- add another knob to control extra params (e.g. dynamic line position offset to experiment with random position changes)
- add "interupt mode": when enabled, pressing some animation button will not turn it on but will override current animation while pressed (for manually inserting high intensity on top of background) 
- come up with a way for smooth transitions between animations when it makes sense
- start thinking how to detect beat from music and match to it (slow and background)

## Explore and improve animations
- revisit existin animations and make them better, figure out what params need to change (may need extra knob for e.g. line width or position)
    - oscilating line: improve easing, currently feels off [e.g. usual equalizer bounce]
    - center fade: faded lines should "continue" past border
    - blinking moving segments: quite versatile - dynamically lowering bpm and then ramping up looks nice on drops
- jerking-displacement movements into line (looks nice when matches some random sound on top of constant beat)
- blink
    !!! blinking random elements look nice, try blinking moving lines (not just constantly visible line)
- reverse of sparkles - turn on whole strip and fade random pixels (seen in real events)
- extending line
- sparkles
- multiple moving lines
    looks nice, e.g. 
    - oscilating lines moving in different directions;
    - multiple quickly moving lines (small gaps) 
    - quickly moving lines abruptly stoping, going back and then reversing again
- smoothly moving lines/pixels that blink separately from movement (to the beat) - should look good
- randomly slowly irregularly moving stripes, merging into each other and back, like bubbles
- observations:
    - moving lines/segments animations also look nice when led strip pointed away from eyes, on wall, etc; high intensity blinks/strobes most effective when pointed right at eyes
    - just switching around multiple animations to the rythm already looks good (randomizes moving animations and inserts flashes)
- etc

## Future poc/learning
- after having final setup, record both manual live light control data next to sound, after creating enough, try to teach some basic AI model to control this [play like me]
- some sort of control by hand motion