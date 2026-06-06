/*        Your Name & E-mail: Isaiah Alcayde ialca006@ucr.edu

*          Discussion Section: 022

 *         Assignment: Lab 5  Exercise 3

 *         Exercise Description:

 *        

 *         I acknowledge all content contained herein, excluding template or example code, is my own original work.

 *

 *         Demo Link: 
}

 */
//#include "timerISR.h"
#include "timerISR_with_sonar_fixed-1.h"
//#include "helper.h"
#include "helper_sonar-1.h"
//#include "periph.h"
#include "periph_sonar-1.h"

// able to share data and read now
volatile double distance = 0.0;
volatile int pwm_h = 5;
volatile int rangeOffset = 0;
volatile int closeRange = 10; // 10 cm
volatile int mediumRange = 15; // 15 cm
// longRange = 15 + and above
volatile int calibrationModeFlag = 0; // 0 = off, 1 = callibration mode 

// TODO: Change this depending on which exercise you are doing.
// Exercise 1: 3 tasks
// Exercise 2: 5 tasks
// Exercise 3: 6 tasks
#define NUM_TASKS 6


//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;

//PERIODS
const unsigned long SONAR_PERIOD = 1000;
const unsigned long DISPLAY_PERIOD = 1;
const unsigned long RGB_PERIOD = 1;
const unsigned long BUTTON_PERIOD = 250;
const unsigned long BRIGHTNESS_PERIOD = 250;
const unsigned long CALIBRATION_PERIOD = 200;

const unsigned long GCD_PERIOD = 1;

task tasks[NUM_TASKS]; // declared task array with NUM_TASKS amount of tasks

enum SonarStates{SonarStart, SonarMeasure};
int SonarTick(int state){
    switch(state){// transitions
        case SonarStart:
            state = SonarMeasure;
            break;
        case SonarMeasure:
            state = SonarMeasure; // stays and measures distance
            break;
        default:
            state = SonarStart;
    }
    switch(state){// actions
        case SonarStart:
            break;
        case SonarMeasure:
            distance = sonar_read(); // measure distance function
            break;
        default:
            break;
    }
    return state;
}

static int displayDigit = 0; // helps assign each slot for the 4D7S
enum DisplayStates{DisplayStart, DisplayOutput};
int DisplayTick(int state){
    int d = (int)(distance + 0.5); // similar dinstace conversion to int instead of double
    switch(state){//transitions
        case DisplayStart:
            state = DisplayOutput;
            break;
        case DisplayOutput:
            state = DisplayOutput;
            break;
        default:
            state = DisplayStart;
    }
    switch(state){//actions
        case DisplayStart:
            break;
        case DisplayOutput: // output the display to 4D7S
            PORTB = (PORTB | 0b00011110); // initialize all off first to remove ghosting effect

            if(calibrationModeFlag == 1){ // if in calibration mode, display the C to the leftside
                int hundreds_place = 0;
                int tens_place = 0;
                int ones_place = 0;
                if(d >= 100){
                    hundreds_place = (d / 100) % 10; // divide the desired place, use mod 10 to keep it whole
                }
                if(d >= 10){
                    tens_place = (d / 10) % 10;
                }
                ones_place = d % 10; // ones place

                if(displayDigit == 0){
                    outNum(12);
                }
                else if(displayDigit == 1){
                    outNum(hundreds_place);
                }
                else if(displayDigit == 2){
                    outNum(tens_place);
                }
                else if(displayDigit == 3){
                    outNum(ones_place);
                }
            }
            else if(distance > 25.0){ // DISPLAY FULL
                if(displayDigit == 0){
                    outNum(15); // F
                }
                else if(displayDigit == 1){
                    outNum(17);
                }
                else if(displayDigit == 2){
                    outNum(18);
                }
                else if(displayDigit == 3){
                    outNum(18);
                }
            }
            else if(distance < 8.0){ // DISPLAY CRAB
                if(displayDigit == 0){
                    outNum(12); 
                }
                else if(displayDigit == 1){
                    outNum(19);
                }
                else if(displayDigit == 2){
                    outNum(10);
                }
                else if(displayDigit == 3){
                    outNum(11);
                }
            }
            else{ // display actual distance
                // extract each digit of the distance
                int thousands_place = 0;
                int hundreds_place = 0;
                int tens_place = 0;
                int ones_place = 0;
                if(d >= 1000){
                    thousands_place = (d / 1000) % 10;
                }
                if(d >= 100){
                    hundreds_place = (d / 100) % 10; // divide the desired place, use mod 10 to keep it whole
                }
                if(d >= 10){
                    tens_place = (d / 10) % 10;
                }
                ones_place = d % 10; // ones place

                if(displayDigit == 0){
                    outNum(thousands_place);
                }
                else if(displayDigit == 1){
                    outNum(hundreds_place);
                }
                else if(displayDigit == 2){
                    outNum(tens_place);
                }
                else if(displayDigit == 3){
                    outNum(ones_place);
                }
            }
            PORTB = SetBit(PORTB, 4 - displayDigit, 0);
            // move next digit, tick is 1ms, so this keeps the display for all 4 places
            displayDigit = (displayDigit + 1) % 4; // use mod to keep only 4 places
            break;
    }
    return state;
}

static int pwm_counter = 0;
enum RGBStates{RGBStart, RGBOn, RGBOff};
int RGBTick(int state){
    switch(state){ // transitions
        case RGBStart:
            pwm_counter = 0;
            state = RGBOn;
            break;
        case RGBOn:
            pwm_counter ++;
            if (pwm_counter >= 10){
                pwm_counter = 0;
                state = RGBOn;
            }
            else if(pwm_counter >= pwm_h){
                state = RGBOff;
            }
            break;
        case RGBOff:
            pwm_counter++;
            if(pwm_counter >= 10){
                pwm_counter = 0;
                state = RGBOn;
            }
            break;
        default:
            state = RGBStart;
    }
    switch(state){// actions
        case RGBStart:
            break;
        case RGBOn: // create purple LED
            PORTC = SetBit(PORTC, 3, 1); // Red led ON
            PORTC = SetBit(PORTC, 4, 0); // green off
            PORTC = SetBit(PORTC, 5, 1); // blue led ON
            break;
        case RGBOff:
            // turn off purple LED
            PORTC = SetBit(PORTC, 3, 0); 
            PORTC = SetBit(PORTC, 4, 0); 
            PORTC = SetBit(PORTC, 5, 0);
            break;
    }
    return state;
}

enum ButtonStates{ButtonStart, ButtonPress};
int ButtonTick(int state){
    switch(state){
        case ButtonStart:
            state = ButtonPress;
            break;
        case ButtonPress:
            state = ButtonPress;
            break;
        default:
            state = ButtonStart;
    }
    switch(state){
        case ButtonStart:
            break;
        case ButtonPress:
            if(calibrationModeFlag == 0){ // only change offset if we are not in calibration mode
                if(GetBit(PINC, 0)){ // left button press
                    rangeOffset -= 1;
                }
                if(GetBit(PINC, 1)){ // right button press
                    rangeOffset += 1;
                }
            }
            break;
        default:
            break;
    }
    return state;
}

enum BrightnessStates{BrightnessStart, BrightnessChange};
int BrightnessTick(int state){
    int d = (int)(distance + 0.5); // similar dinstace conversion to int instead of double
    switch(state){
        case BrightnessStart:
            state = BrightnessChange;
            break;
        case BrightnessChange:
            state = BrightnessChange;
            break;
        default:
            state = BrightnessStart;
    }
    switch(state){ // actions
        case BrightnessStart:
            break;
        case BrightnessChange:
            if(calibrationModeFlag == 0){ // only upate when we are not in calibration mode, we do not want to override anything
                closeRange = 10 + rangeOffset;
                mediumRange = 15 + rangeOffset;
            }
            if(d < closeRange){ // if too close, set brightness to 100%
                pwm_h = 10;
            }
            else if(d <= mediumRange){// in medium range, set to 50%
                pwm_h = 5;
            }
            else{
                pwm_h = 1;
            }
            break;
        default:
            break;
    }
    return state;
}

enum CalibrationStates{CalibrationStart, CalibrationCheck, CalibrationUpdate};
static int buttonCounter = 0; // checks to see how long button is being held
int CalibrationTick(int state){
    int d = (int)(distance + 0.5); // similar dinstace conversion to int instead of double
    int leftPressed = GetBit(PINC, 0); // left button press
    switch(state){ // transitions
        case CalibrationStart:
            buttonCounter = 0;
            state = CalibrationCheck;
            break;
        case CalibrationCheck:
            if(leftPressed){ // if button being held
                buttonCounter ++;
                if(buttonCounter >= 10){ // 200 ms * 10 = 2 seconds
                    buttonCounter = 0; // reset back to 0 to get back into normal mode
                    state = CalibrationUpdate;
                }
            }
            else{
                buttonCounter = 0;
            }
            break;
        case CalibrationUpdate:
            if(leftPressed){
                state = CalibrationCheck;
            }
            break;
        default:
            state = CalibrationStart;
            break;
    }
    switch(state){// actions
        case CalibrationStart:
            break;
        case CalibrationCheck:
            calibrationModeFlag = 0; // normal
            break;
        case CalibrationUpdate:
            // now in callibration update mode
            calibrationModeFlag = 1;
            closeRange = d;
            mediumRange = (int) (d + d * 0.5); // sesnor reading + sensor reading * 0.5
            rangeOffset = 0; // reset offset to update to new distances
            break;
        default:
            break;
    }
    return state;
}

void TimerISR() {
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}


int main(void) {
    //TODO: initialize all your inputs and ouputs
    DDRC = 0b00111100; // initialize analog inputs
    PORTC = 0b00000000; // left button is pc0, pc1 = right button, pc2 is segment G, OUTPUTS: red led = a3, green = a4, blue = a5, 

    // initialize outputs
    DDRD = 0b11111100; // all digital. pins are active except 0 and 1
    PORTD = 0b00000000;

    DDRB = 0b00111110;  // all digital pins are active (0 through 5), PC0 is for echo sensor
    PORTB = 0b00011110;

    ADC_init();   // initializes ADC
    sonar_init(); // initializes sonar

    // Sonar Task
    tasks[0].state = SonarStart;
    tasks[0].elapsedTime = SONAR_PERIOD;
    tasks[0].period = SONAR_PERIOD;
    tasks[0].TickFct = &SonarTick;

    // Display Task
    tasks[1].state = DisplayStart;
    tasks[1].elapsedTime = DISPLAY_PERIOD;
    tasks[1].period = DISPLAY_PERIOD;
    tasks[1].TickFct = &DisplayTick;

    // RGB Task
    tasks[2].state = RGBStart;
    tasks[2].elapsedTime = RGB_PERIOD;
    tasks[2].period = RGB_PERIOD;
    tasks[2].TickFct = &RGBTick;

    // Button Task
    tasks[3].state       = ButtonStart;
    tasks[3].period      = BUTTON_PERIOD;
    tasks[3].elapsedTime = BUTTON_PERIOD;
    tasks[3].TickFct     = &ButtonTick;

    // Brightness Task
    tasks[4].state       = BrightnessStart;
    tasks[4].period      = BRIGHTNESS_PERIOD;
    tasks[4].elapsedTime = BRIGHTNESS_PERIOD;
    tasks[4].TickFct     = &BrightnessTick;

    tasks[5].state       = CalibrationStart;
    tasks[5].period      = CALIBRATION_PERIOD;
    tasks[5].elapsedTime = CALIBRATION_PERIOD;
    tasks[5].TickFct     = &CalibrationTick;

    TimerSet(GCD_PERIOD);
    TimerOn();

    while (1) {}

    return 0;
}