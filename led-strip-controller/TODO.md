## IDEAS to explore
- control ideas: 
    - main buttons to quickly switch between groups, extra button set to switch current animation within a group (without changing what's playing currently, so can select what to switch next to, ideally later set bpm also for next)
        e.g. playing one main, switching to high intensity, then want to switch to different main right away
        e.g. playing one main, want to switch to high intensity with low bpm to increase it during playtime [without backgroun bpm control would switch to last bpm setting for high intensity]
    - crossfade switch - enable when need a nice fade-in fade-out when switching animation (different from immediate switch for high-intensite)
    - match beat swith - animation will match beat (both bpm and beat moment)


- need more buttons to quickly switch without changing groups first
- remember bpm setting per animation group?
- setup an extended controller with IR remote + basic 8x8 led screen (to select group and a specific animation/variation by number)
- "reset beat" button - reset current animation beat to now (especially useful for syncing slow animation to slow beat manually)
- add another knob to control extra params (e.g. dynamic line position offset to experiment with random position changes)
- add "interupt mode": when enabled, pressing some animation button will not turn it on but will override current animation while pressed (for manually inserting high intensity on top of background) 
- come up with a way for smooth transitions between animations when it makes sense [have a switch to enable fade in/out mode?]
- start thinking how to detect beat from music and match to it (slow and background)

## Explore and improve animations
- revisit existin animations and make them better, figure out what params need to change (may need extra knob for e.g. line width or position)
    - oscilating line: improve easing, currently feels off [e.g. usual equalizer bounce]
    - center fade: faded lines should "continue" past border
    - blinking moving segments: quite versatile - dynamically lowering bpm and then ramping up looks nice on drops
- jerking-displacement movements into line (looks nice when matches some random sound on top of constant beat)
- random broken blink/stutter effect on background animations (like it's breaking up, may look good on some occasions)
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


## Combinations that look good:
A)
- moving lines [+stuttering+blinking on top] -> low bpm random flashing segments [increase bpm till drop] -> turn off -> random flashing segments high bpm [may decrease as music intensity goes down]