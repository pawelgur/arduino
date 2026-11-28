#include <FastLED.h>
#include <EEPROM.h> // for saving values in long term storage

/*
  Todo:
  - try adding button trigger to e.g. abruptly turn off brightness, or to blink, later to be transformed to sound trigger
  - animations:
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
    - simple "turn on to brightness"

  - features
    - animation switch
    - animation parameter switch

  General concept: 
    during each tick we calculate current animation state (which leds should be lighted up) and set it on `leds`,
    FastLed.show() will then sync actual led strip with what we set on `leds`

*/

#define NUM_LEDS 60 //27
#define DATA_PIN 11
const int BUTTON_PINS[] = {8, 9, 10}; 
const int KNOB_PIN = 0; // knob

// #define LED_COLOR CRGB(CRGB::Blue)
// #define LED_COLOR CRGB(CRGB::LightGoldenrodYellow)
// #define LED_COLOR CRGB(CRGB::YellowGreen)
#define LED_COLOR CRGB(CRGB::OrangeRed)

int currentMode = 0;
int subMode = 0;

const int modeCount = 10;
const int subModeCount = 2;
const String modes[] = {
  "blink_full", 
  "blink_random",
  "blink_movingLines", // sub: backwards
  "blink_oscilatingLines", // sub: diffferent length
  "blink_randomLines",
  "line_standard",
  "pulse_",       // sub: manual control
  "fading_lines_base", // sub: backwards
  "fading_lines_center", // sub: oscilating
  "poc_"
};

// Define the array of leds
CRGB leds[NUM_LEDS];

void setup() { 
  // sanity check delay - allows reprogramming if accidently blowing power w/leds
  // delay(2000);

  Serial.begin(9600);
  Serial.println("STARTING");

  pinMode(BUTTON_PINS[0], INPUT_PULLUP);
  pinMode(BUTTON_PINS[1], INPUT_PULLUP);
  pinMode(BUTTON_PINS[2], INPUT_PULLUP);

  FastLED.setBrightness(255);

  // Uncomment/edit one of the following lines for your leds arrangement.
  FastLED.addLeds<NEOPIXEL, DATA_PIN>(leds, NUM_LEDS);  // GRB ordering is assumed

  currentMode = EEPROM.read(0); // restore saved mode
  Serial.println(currentMode);
}


unsigned long currentMillis = 0;    // stores the value of millis() in each iteration of loop()
int fps = 120;  // limits cycles, not sure if really needed but might decrease load a bit
int knobValue = 0; // 0-1022

void loop() {   
  currentMillis = millis();
  knobValue = analogRead(KNOB_PIN);

  // Serial.println(knobValue);
  // Serial.println(currentMode);

  onButtonClick(0, [](){
    subMode = 0;
    currentMode--;
    if (currentMode <= 0) {
      currentMode = modeCount - 1;
    }
    EEPROM.update(0, currentMode); // save selected mode, not only up to 256 
  });
  onButtonClick(1, [](){
    subMode = 0;
    currentMode++;
    if (currentMode >= modeCount) {
      currentMode = 0;
    }
    EEPROM.update(0, currentMode); // save selected mode, not only up to 256 
  });
  onButtonClick(2, [](){
    subMode++;
    if (subMode >= subModeCount) {
      subMode = 0;
    }
    Serial.println(subMode);
  });


  delay(1000/fps);
 
  FastLED.show();

  // general turn off switch
  if (knobValue < 20) {
    fadeToBlackBy(leds, NUM_LEDS, 255); 
    return;
  }

  if (modes[currentMode].indexOf("blink_") == 0) {
    animation_blink(currentMode);
  }
  if (modes[currentMode].indexOf("line_") == 0) {
    animation_movingLine();
  }
  if (modes[currentMode].indexOf("pulse_") == 0) {
    animation_pulse();
  }
  if (modes[currentMode].indexOf("fading_lines_") == 0) {
    animation_fadingLines();
  }
  if (modes[currentMode].indexOf("poc_") == 0) {
    animation_poc();
  }
  

  // blur();  

  

}

/////////////////////// UTILS

void lightLeds(int start, int length, CRGB color) {
  // WARNING: need to be careful not to set/access anything outside array size otherwise it might affect any other var
  //    e.g. out of bounds here affected value of `lastLineUpdate` O.o
  for (int j = start; j < (start + length) && j < NUM_LEDS; j++) {
    leds[j] = color;
  }
}

void lightLedCustom(bool (*filter)(int index), CRGB color) {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (filter(i)) {
      leds[i] = color;
    }
  }
}


// allows registering click handlers on multiple buttons
/*
  example:
   onButtonClick(0, [](){
    Serial.println(bpm);
  });
*/
int buttonState[] = {1, 1};
void onButtonClick(int buttonIndex, void (*handler)()) {
  int newButtonState = digitalRead(BUTTON_PINS[buttonIndex]); // 0 or 1
  if (buttonState[buttonIndex] == 1 && newButtonState == 0) {
    handler();
  }
  buttonState[buttonIndex] = newButtonState;
}

/////////////////////// ANIMATIONS

//  blink -----------

/*
  Blink with bpm controlled by knob
  Notes:
  - low bpm (60 - 150) looks ok when matches music bpm
  - 300-600 fairly standard strobe effect 
  - 800+ very intensive, for peak perechod (not fading fast enough for full black)
  - RANDOM mode looks nice - matching with beat in low moments leds dance themselves, then increasing intensity according to music

  Main modes:
  - 0 full blink - strobe for perechod, but also short bursts of intensive blink to the rythm
  - 1 random led blink - nice, sparkles
  - 2 moving lines with gaps - not bad, short lines (2led) look quit good too
    - sub1: backwards moving lines with gaps - looks nice when toggling direction to the rythm or music otherwise (todo: figure out how to automate)
  - 3 oscilating lines with gaps - by line length, looks good when matching beat, looks good on high intensity too
    note: real oscilatioon (by pixel) did not look good, even when moving
  - 4 random sync lines - NICE, for beat matching and increasing intensive, 


  Future ideas:
  - beat matching with "quick burst" (of medium to high intensite) on demand (button press)
  - rythm (or other, e.g. bass) matching
  - dynamic bpm sensing music intensity

  
*/

// todo: add mode switch [full, random]
int bpm = 500;

const int minBpm = 10;
const int maxBpm = 1400; // from ~1500 bpm it doesn't look like blinking anymore even with higher fps

// blinks random leds - looks nice on high bpm, on lower bpm fine too, may be nicer with "minimum 2 lit leds" config, more symetric movement might also be better
bool randomFilter(int index) {
  return random(0, 3) > 1;
}

// blinks moving segments with gaps that move along whole strip
/*
  modes:
  0 - standard moving forward line
  1 - move back
  2 - randomized
*/
int segmentIndex = 0; 
bool movingForward = true;
int segmentOffset = 0; // allows moving whole segment position
void lightSyncSegments(CRGB color, int mode, int lineWidth, int gapWidth, int increment = 1) {
  int segmentWidth = gapWidth + lineWidth;

  for (int i = 0; i < NUM_LEDS; i++) {
    // this works  backwards:
    // if ((i + segmentIndex) % segmentWidth < lineWidth) {
    //   leds[i] = color;
    // }
    
    int adjI = i % segmentWidth; // note: `mod` can be used as tool to repeat same calculation logic to multiple intervals, i.e. to split into intervals
    int endI = lineWidth + segmentIndex;
    int prevEndI = segmentIndex - gapWidth; // end of previous segment that eventually overlaps
    if ((adjI >= segmentIndex && adjI < endI) || adjI < prevEndI) {
      leds[i] = color;
    }

  }
  if (mode == 0) {
    segmentIndex += increment;
    if (segmentIndex >= segmentWidth) {
      segmentIndex = 0;
    }
  }
  if (mode == 1) {
    segmentIndex -= increment;
    if (segmentIndex < 0) {
      segmentIndex = segmentWidth - 1;
    }
  }
  if (mode == 2) {
    segmentIndex = random(0, segmentWidth);  // looks nice, random but keeps constant gaps
  }
}

bool beatTop = false;
const int oscilationRange =  5;//5; // needs bigger led density to look better on higher ranges
void lightSyncSegmentsOscilating(CRGB color, int lineWidth, int gapWidth, int bpm, bool moving) {
  int segmentWidth = gapWidth + lineWidth;

  segmentIndex = beatsin8(bpm/2, 0, oscilationRange);

  if (moving) {
    // bump segment every X milliseconds after each full beat
    if ((segmentIndex) == oscilationRange) {
      beatTop = true;     
    }
    if ((segmentIndex) == 0 && beatTop) {
      // full beat
      beatTop = false;     

      EVERY_N_MILLISECONDS(700) { // shouldn't be faster than beat
        segmentOffset++;
        if (segmentOffset >= segmentWidth) {
          segmentOffset = 0;
        }
      } 
    }
  } else {
    segmentOffset = 0;
  }

  segmentIndex += segmentOffset; 
  
  // Serial.println(segmentIndex);
  
  for (int i = 0; i < NUM_LEDS; i++) {
    int adjI = i % segmentWidth;
    int endI = lineWidth + segmentIndex;
    int prevEndI = segmentIndex - gapWidth;
    if ((adjI >= segmentIndex && adjI < endI) || adjI < prevEndI) {
      leds[i] = color;
    }
  }
}

bool blinkOn = false;
void animation_blink(int mode) { 
  bpm = map(knobValue, 0, 1022, minBpm, maxBpm); 
  
  int delay = (60000/bpm)/2;
  EVERY_N_MILLISECONDS_I(timingObj, delay) {
      if (blinkOn) {
        fadeToBlackBy(leds, NUM_LEDS, 255); 
        // lightLeds(0, NUM_LEDS, CRGB::Black); // alternative
      } else {
        if (mode == 0) {
          // full
          lightLeds(0, NUM_LEDS, LED_COLOR);
        }
        if (mode == 1) {
          // random
          lightLedCustom(randomFilter, LED_COLOR);
        }
        if (mode == 2) {
          // moving lines with gaps
          // todo: separate line speed control
          if (subMode == 1) {
            // backward
            lightSyncSegments(LED_COLOR, 1, 7, 6);  
          } else {
            // forward
            lightSyncSegments(LED_COLOR, 0, 7, 6);
          }          
        }
        if (mode == 3) {
          // back-forth by line length
          if (subMode == 1) {
             // smaller segments with bigger gaps
             lightSyncSegments(LED_COLOR, 0, 4, 8, 6);
           } else {
            // 4 segments
            lightSyncSegments(LED_COLOR, 0, NUM_LEDS/8, NUM_LEDS/8, NUM_LEDS/8);
           }
          
          
          // note: doesn't look good, moving by whole line length is better
          // oscilating lines with gaps
          // if (subMode == 1) {
          //   lightSyncSegmentsOscilating(LED_COLOR, 8, 5, 130, true);
          // } else {
          //   lightSyncSegmentsOscilating(LED_COLOR, 8, 5, 130, false);
          // }
        }
        if (mode == 4) {
          // random blinking lines with equal gaps
          lightSyncSegments(LED_COLOR, 2, 8, 10); // needs big gaps smaller lines otherwise they start seem merging and won't look so good
        }
      }

      blinkOn = !blinkOn;
  }
  timingObj.setPeriod(delay); // needed for macro to get latest delay changes (not just use initial value)
}

//  blink END -----------

// movingLine ---------------------------

/*
  TODO: changing bpm dynamically creates chaos, which look quite cool in some cases (spawns new lines)
    likely also due to extra voltage instability on low values 
      -> resistor, diode nor connecting to separate 3.5v doesn't even out voltage, which pops only when leds light up so probably need separate power source

*/

int waveBpm = 60;
int waveLength = 18;// NUM_LEDS/3;
bool oscilating = false;

void animation_movingLine() {
  waveBpm = map(knobValue, 0, 1022, 10, 200);

  lightLeds(0, NUM_LEDS, CRGB::Black);
  
  uint8_t ledIndex;
  // Serial.println(subMode);
  if (subMode == 1) {
    ledIndex = beatsin8(waveBpm, 0, NUM_LEDS - waveLength); // oscilate (back and forth) - can be used as an equalizer    
  } else {
    ledIndex = map(beat8(waveBpm), 0, 255, 0, NUM_LEDS - 1 ); // reset to start
  }

  lightLeds(ledIndex, waveLength, LED_COLOR);
  // EVERY_N_MILLISECONDS(10) {
  //   fadeToBlackBy(leds, NUM_LEDS, 100); // every time it's called, it will reduce brightness by x to get fading effect
  // }
  
}


// movingLine END ---------------------------

// pulse ---------------------------
int maxBrightness[NUM_LEDS];
bool maxBrightnessInitialized = false;
void animation_pulse() {
  if (subMode == 0) {
    int bpm = map(knobValue, 0, 1022, 10, 200);
    int fraction = beatsin8(bpm, 0, 255);
    fraction = applyEasing(fraction, 255, easeInExpo);
    CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
    lightLeds(0, NUM_LEDS, color);
    return;
  }

  // simple brightness control by knob
  // int fraction = map(knobValue, 0, 500, 0, 255);
  // CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
  // lightLeds(0, NUM_LEDS, color);


  if (!maxBrightnessInitialized) {
    for (int i = 0; i < NUM_LEDS; i++) {
      maxBrightness[i] = applyEasing(i, NUM_LEDS, easeInQuad);
    }
    maxBrightnessInitialized = true;
  }
  // for (int i = 0; i < NUM_LEDS; i++) {
    // int bpm = map(knobValue, 0, 1022, 10, 200);
    // int fraction = beatsin8(bpm, 0, 255);
    // fraction = applyEasing(fraction, 255, easeInExpo);
    // fraction = constrain(fraction, 0, maxBrightness[i]);
    // CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
    // leds[i] = color;
  // }
  // TODO
  int bpm = map(knobValue, 0, 1022, 10, 200);
  int index = beatsin8(bpm, 0, NUM_LEDS);
  CRGB color = blend(CRGB::Black, LED_COLOR, maxBrightness[index]);
  leds[index] = color;
}

// pulse END -----------------------------

// fading lines START -----------------------------

void lightFadingSegments(int segmentFIndex, CRGB color, int lineWidth, int gapWidth, bool reverse = false) {
  int segmentWidth = gapWidth + lineWidth;

  for (int i = 0; i < NUM_LEDS; i++) {    
    int adjI = i % segmentWidth; // note: `mod` can be used as tool to repeat same calculation logic to multiple intervals, i.e. to split into intervals
    int activeDistance = -1;
    
    int distanceToIndex = segmentFIndex - adjI;
    if (distanceToIndex >= 0 && distanceToIndex <= lineWidth) {
      activeDistance = distanceToIndex;
    }

    // handle overlap between segments
    int nextIndex = segmentFIndex + segmentWidth;
    int distanceToNextIndex = nextIndex - adjI;
    if (distanceToNextIndex >= 0 && distanceToNextIndex <= lineWidth) {
      activeDistance = distanceToNextIndex;
    }

    if (activeDistance >= 0) {
      int fraction = map(activeDistance, 0, lineWidth, 255, 0);
      if (reverse) {
        fraction = map(activeDistance, 0, lineWidth, 0, 255);
      }
      fraction = applyEasing(fraction, 255, easeInCubic);
      CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
      leds[i] = color;   
    }

  }
}

/*
  oscilating look nice for beat matching
  one way looks better as general animation
*/
void animation_fadingLines() {

  // moving from center
  if (modes[currentMode].indexOf("center") > 0) {
    int sideLength = NUM_LEDS/4;
    int bpm = map(knobValue, 0, 1022, 10, 200);
    // int start = map(knobValue, 0, 1022, 0, NUM_LEDS/2); // test
    int start = beatsin8(bpm, 0, NUM_LEDS/2);
    if (subMode == 1) {
      // one way
      start = map(beat8(bpm), 0, 255, 0, NUM_LEDS/2);
    }
    
    int startF = map(start, 0, NUM_LEDS/2, NUM_LEDS/2, NUM_LEDS); // forward
    int startB = map(start, 0, NUM_LEDS/2, NUM_LEDS/2, 0); // backwards

    // int start = map(beat8(bpm), 0, 255, NUM_LEDS/2, NUM_LEDS);
    lightLeds(0, NUM_LEDS, CRGB::Black);
    for (int i = 0; i < NUM_LEDS; i++) {
      int distanceFromStartF = startF - i;
      if (distanceFromStartF >= 0 && distanceFromStartF < sideLength && i >= NUM_LEDS/2) {
        int fraction = map(distanceFromStartF, 0, sideLength, 255, 0);
        fraction = applyEasing(fraction, 255, easeInCubic);
        CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
        leds[i] = color;   
      }

      int distanceFromStartB = i - startB;
      if (distanceFromStartB >= 0 && distanceFromStartB < sideLength && i < NUM_LEDS/2) {
        int fraction = map(distanceFromStartB, 0, sideLength, 255, 0);
        fraction = applyEasing(fraction, 255, easeInCubic);
        CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
        leds[i] = color;   
      }
    }
  }

  // multiple moving in one direction
  if (modes[currentMode].indexOf("base") > 0) {
    int gapWidth = 8;
    int lineWidth = 6;
    int segmentWidth = gapWidth + lineWidth;
    int bpm = map(knobValue, 0, 1022, 10, 150);
    int start = map(beat8(bpm), 0, 255, 0, segmentWidth);
    if (subMode == 1) {
      start = map(beat8(bpm), 0, 255, segmentWidth, 0);
    }
    // int start = map(knobValue, 0, 1022, 0, segmentWidth);
    lightLeds(0, NUM_LEDS, CRGB::Black);
    lightFadingSegments(start, LED_COLOR, lineWidth, gapWidth, subMode == 1);
  } 

  
}

// fading lines END ----------------------------



// note on brightness: no  visible difference closer to max brigtness
void animation_poc() {
  // int bpm = map(knobValue, 0, 1022, 10, 200);
  // int fraction = beatsin8(bpm, 0, 255);


  // int start = map(knobValue, 0, 1022, 0, NUM_LEDS);
  // CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
  // lightLeds(0, NUM_LEDS, color);
  // Serial.println(quadwave8(map(knobValue, 0, 1022, 0, 255)));
  // CRGB color = blend(CRGB::Black, LED_COLOR, 0);
  // lightLeds(0, NUM_LEDS, CRGB::Black);
  // lightLeds(start, 20, LED_COLOR);

 

  // fading line from two sides
  // int start = map(knobValue, 0, 1022, 0, NUM_LEDS);
  // int lineLength = 1;
  // int sideLength = 8;
  // int realStart = start - lineLength/2 - sideLength;
  // int realEnd = realStart + lineLength + sideLength*2;
  // for (int i = 0; i < NUM_LEDS; i++) {
  //   if (i < realStart || i >= realEnd) {
  //     leds[i] = CRGB::Black;
  //     continue;
  //   }
  //   if ((i > realStart + sideLength) && (i < realEnd - sideLength)) {
  //     leds[i] = LED_COLOR;
  //     continue;
  //   }
  //   int distanceFromCenter = 0;
  //   if (i < start) {
  //     distanceFromCenter = start - lineLength/2 - i;      
  //   } else {
  //     distanceFromCenter = i - (start + lineLength/2);
  //   }
  //   // int fraction = 150 - map(distanceFromCenter, 0, sideLength, 0, 150);
  //   int fraction = map(distanceFromCenter, 0, sideLength, 255, 0);
  //   fraction = applyEasing(fraction, 255, easeInCubic);

  //   CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
  //   leds[i] = color;
  // }

  // fading line from one side (line extends from start, fading behind)
  // TODO: multiple fading lines
  // int bpm = map(knobValue, 0, 1022, 10, 200);
  // int start = map(beat8(bpm), 0, 255, 0, NUM_LEDS);
  // int lineLength = 1;
  // int sideLength = 8;
  // lightLeds(0, NUM_LEDS, CRGB::Black);
  // for (int i = 0; i < NUM_LEDS; i++) {
  //   int distanceFromStart = start - i;
  //   if (distanceFromStart > 0 && distanceFromStart < sideLength) {
  //     int fraction = map(distanceFromStart, 0, sideLength, 255, 0);
  //     fraction = applyEasing(fraction, 255, easeInCubic);
  //     CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
  //     leds[i] = color;   
  //   }
  // }




  // // wave function demo based on brightness
  // for (int i = 0; i < NUM_LEDS; i++) {
  //   int fraction = 0;
  //   // int fraction =  map(i, 0, NUM_LEDS/2, 0, 255);
  //   if (subMode == 1) {
  //     // fraction = cubicwave8(fraction); // this one is more "expressive"
  //     fraction = applyEasing(i, NUM_LEDS, easeInExpo);
  //   } else {
  //     // fraction = quadwave8(fraction);
  //     fraction = applyEasing(i, NUM_LEDS, easeInCubic);
  //   }
  //   CRGB color = blend(CRGB::Black, LED_COLOR, fraction);
  //   leds[i] = color;
  // }


  
}


/////////////////////// EASING FUNCTIONS START

// wrapper function to transform integer range into float, which is easier to manage maintain than counting max decimals,
//  for floats max is always 1
int applyEasing(int i, int itemCount, float (*easingFunc)(float x)) {
  float step = (float)1 /(float)itemCount;
  float x = i * step;
  
  float y = easingFunc(x); 

   // transform back to actual int rangge
  return y * itemCount;
}

float easeInQuad(float x) {
  return x * x;
}

float easeInCubic(float x) {
  return pow(x, 3);
}

float easeInQuint(float x) {
  return pow(x, 5);
}

// exponentional - nothing long at start and quick bump at the end
float easeInExpo(float x) {
  if (x == 0) {
    return 0;
  }
  return pow(2, 10 * x - 10);
}

/////////////////////// EASING FUNCTIONS END


/////////////////////// OLD START 

/////////// learning START

int blurLineLength = 5;
void blur() {
  /*
    generates pulsating effect eminating from lighted leds
    - difficult to exactly configure how far blur goes, how long it takes
  */

  EVERY_N_MILLISECONDS(1000) {
    // light up center of strip
    lightLeds(NUM_LEDS/2 - blurLineLength/2, blurLineLength, LED_COLOR);
  }
  
  EVERY_N_MILLISECONDS(10) {
    // "spreads" light to adjacent leds every time it's called eventually fadaing away
    blur1d(leds, NUM_LEDS, 200);  //172
  }

}

///////// learning END




