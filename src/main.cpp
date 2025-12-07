
/*
The pins of my LCD display is LED goes to 3.3V,
SCK goes to pin 13, sda to 11, a0 to 9, 
reset to 8, cs to 10, gnd to ground, vcc to 5v.

*/
#include "juyti001_displayGame.h"
#include "helper.h"
#include "irAVR.h"
#include "periph.h"
#include "juyti001_playerGrids.h"
#include "spiAVR.h"
#include "ST7735_LCD.h"
#include "serialATmega.h"
#include "timerISR.h"
#include "juyti001_write.h"


//declare global variables
//
bool screenCLEARED = 0;
//buzzer
volatile uint8_t tone_step = 0;      // Current step in the tone sequence
volatile uint16_t current_icr = 0;  // Current ICR1 value
bool play_buzzer = false;
unsigned char buzzer_counter =0;
// states
int screen_st_curr = 1;
//counters
int startScreenCounter = 0;
int opponentTextCounter = 0;
int currShip = 0;
int gameStartcount = 0;
//ir
decode_results results;
bool power_button = false;
bool mute_button = false;
bool turngame_backon = false;
bool restart_game = false;
//joystick
int joyDirection = 0;
bool joystick_button_pressed = 0;
int up,down,left,right;
//button
int buttonOne = 0;
int pressedAlready = 0;



const float noteFreq[] = {
    // ----- Octave 4 -----
    261.63,     // 0: C4
    277.18,     // 1: C#4 / Db4
    293.66,     // 2: D4
    311.13,     // 3: D#4 / Eb4
    329.63,     // 4: E4
    349.23,     // 5: F4
    369.99,     // 6: F#4 / Gb4
    392.00,     // 7: G4
    415.30,     // 8: G#4 / Ab4
    440.00,     // 9: A4
    466.16,     // 10: A#4 / Bb4
    493.88,     // 11: B4

    // ----- Octave 5 -----
    523.25,     // 12: C5
    554.37,     // 13: C#5 / Db5
    587.33,     // 14: D5
    622.25,     // 15: D#5 / Eb5
    659.25,     // 16: E5
    698.46,     // 17: F5
    739.99,     // 18: F#5 / Gb5
    783.99,     // 19: G5
    830.61,     // 20: G#5 / Ab5
    880.00,     // 21: A5
    932.33,     // 22: A#5 / Bb5
    987.77,     // 23: B5

    // ----- Octave 6 -----
    1046.50,    // 24: C6
    1108.73,    // 25: C#6 / Db6
    1174.66,    // 26: D6
    1244.51,    // 27: D#6 / Eb6
    1318.51,    // 28: E6
    1396.91,    // 29: F6
    1479.98,    // 30: F#6 / Gb6
    1567.98,    // 31: G6
    1661.22,    // 32: G#6 / Ab6
    1760.00,    // 33: A6
    1864.66,    // 34: A#6 / Bb6
    1975.53     // 35: B6
};

float song[48] {739.99,554.37,739.99,554.37,739.99,554.37,
  739.99,554.37,739.99,554.37,739.99,554.37,
  493.88,440.00,554.37,554.37,440.00,493.88,
  659.25,622.25,659.25,739.99,622.25,493.88,
  739.99,493.88,739.99,493.88,739.99,493.88,
  739.99,466.16,739.99,466.16,783.99,783.99,
  739.99,587.33,739.99,587.33,659.25,739.99,
  659.25,659.25,587.33,587.33,554.37,554.37,
};

const uint8_t song2[64] = {
    17, 21, 23, 23, 
    17, 21, 23, 23, 
    17, 21, 23, 28, 
    26, 26, 23, 24, 
    23, 19, 16, 16,
    16, 16, 16, 14,
    16, 19, 16, 16,
    16, 16, 16, 16,
    
    17, 21, 23, 23, 
    17, 21, 23, 23, 
    17, 21, 23, 28, 
    26, 26, 23, 24, 
    28, 23, 19, 19, 
    19, 19, 19, 23,
    19, 14, 16, 16,
    16, 16, 16, 16,
};




#define NUM_TASKS 4

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	signed 	 char state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;



//TODO: Define Periods for each task
const unsigned long screen_task_period = 50;
const unsigned long passive_buzzer_task_period = 50;
const unsigned long IR_remote_task_period = 50;
const unsigned long joystick_task_period = 50;

// e.g. const unsined long TASK1_PERIOD = <PERIOD>
const unsigned long GCD_PERIOD = 50;//TODO:Set the GCD Period


task tasks[NUM_TASKS]; // declared task array with 5 tasks


//TODO: Declare your tasks' function and their states here
enum Screen_States {SCREEN_START, SCREEN_WAIT, P1_CREATE, P2_CREATE, P1_TURN, GAME_OVER, SCREEN_OFF, GAME_STARTING};
int Screen_Tick(int state);

enum passive_buzzer_States {PASSIVE_BUZZER_START, PASSIVE_BUZZER_WAIT};
int Tick_passive_buzzer(int state);

enum IR_Remote_States {IR_REMOTE_START, IR_REMOTE_READ,IR_REMOTE_READ_2};
int IR_Remote_Tick(int state);

enum Joystick_States { JOYSTICK_START, JOYSTICK_READ };

int Joystick_Tick(int state);

void TimerISR() {
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}

//TODO: Create your tick functions for each task
int Screen_Tick(int state){
  buttonOne = (PINC & 0x01) == 1;


  switch(state) {
    case SCREEN_START:
        screen_st_curr = 1;
        ClearBoard(player1Board);
        ClearBoard(player2Board);
        currShip = 0;
        currCellNum = shipLengths[currShip];   
        currShipPlaceX = 78;
        currShipPlaceY = 50;
        shipDirection = 0;

        screenCLEARED = 0;
        pressedAlready = 0;
      if (buttonOne) { // button 1 is pressed
        //state = P1_CREATE;
        state = SCREEN_WAIT;
        screen_st_curr = 2;
      }
      break;
    case SCREEN_WAIT:
      if (buttonOne) { // button 1 is pressed
        state = SCREEN_WAIT;
      }
      else {
        state = P1_CREATE;
        //screen_st_curr = 2;
      }
      break;
    case P1_CREATE: 
      if (currCellNum == 0) {
        state = P2_CREATE;
        screen_st_curr = 3;

        currShip = 0;
        currCellNum = shipLengths[currShip];   
        currShipPlaceX = 78;
        currShipPlaceY = 50;
        shipDirection = 0;

        screenCLEARED = 0;
        pressedAlready = 0;
      }
      break;
    case P2_CREATE: 
      if (currCellNum == 0) {
        state = GAME_STARTING;
        screen_st_curr = 8;

        currShip = 0;
        currCellNum = shipLengths[currShip];   
        currShipPlaceX = 78;
        currShipPlaceY = 50;
        shipDirection = 0;

        screenCLEARED = 0;
        pressedAlready = 0;
      }
      break;
  }

  switch(state) {
    case SCREEN_START:
      SetCSToLow_display_two(); //turn on communication for display two
      SetCSToHigh_display_one(); //turn off communication for display one
      
      Send_Command(0x2C);  // RAMWR

      for (long j = 0; j < (129 * 128); j++) {  // Rectangle size: 129x128 pixels
        Send_data(0x00);  // Make the whole display black
        Send_data(0x00);  
        Send_data(0x00); 
      }

       // ⭐ ADD THIS: Draw "BATTLE SHIPS" ⭐
      //DrawString(90, 60, "BATTLESHIPS", 0xFFFF, 0x0000);
      DrawStringBig(115, 75, "BATTLESHIP", 0xFFFF, 0x0000, 2);
      //DrawString(115,75,"BATTLESHIPS",0xFFFF,0x0000);
      
      
      //DrawBoat(90, 70);


      startScreenCounter++;
      if (startScreenCounter < 2) {
        DrawString(75,50,"START",0xFFFF,0x0000);
      }
      else {
        DrawString(75,50,"START",0x0000,0x0000);
      }
      

      SetCSToLow_display_one();  // turn on communication for display one
      SetCSToHigh_display_two(); // turn off communication for display two

      Send_Command(0x2C);  // RAMWR

      for (long j = 0; j < (129 * 128); j++) {  // Rectangle size: 129x128 pixels
        Send_data(0x00);  // Make the whole display black
        Send_data(0x00);  
        Send_data(0x00); 
      }

      DrawStringBig(115, 75, "BATTLESHIP", 0xFFFF, 0x0000, 2);
      //DrawString(115,75,"BATTLESHIPS",0xFFFF,0x0000);
      if (startScreenCounter < 2) {
        DrawString(75,50,"START",0xFFFF,0x0000);
      }
      else {
        DrawString(75,50,"START",0x0000,0x0000);
      }

      if (startScreenCounter >= 2) startScreenCounter = 0;

      if(restart_game == true){
        state = SCREEN_OFF;
        screen_st_curr = 7;
      }

      break;

    case P1_CREATE:
      if(!((currShipPlaceX < (54 - 12 * (4 - currCellNum))) || (currShipPlaceY > (50 + 12 * (4 - currCellNum))))) {
        updateGridPositions(currShipPlaceX,currShipPlaceY);
        if (buttonOne && !pressedAlready) {
          if (shipDirection == 0) { 
          // horizontal
            //DrawBoxesHorizontal(currShipPlaceX, currShipPlaceY, 11, 11, BLACK, 4);

            uint16_t eraseColor;
            
            for (uint8_t i = 0; i < currCellNum; i++) {
              eraseColor = player1Board[gridY][gridX + i] == 1 ? GREEN: BLACK;
              DrawBoxesHorizontal(currShipPlaceX - i * 12, currShipPlaceY, 11, 11, eraseColor, 1);
            }

            DrawBoxesVertical(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
            shipDirection = 1;
          } else { 
          // vertical
            //DrawBoxesVertical(currShipPlaceX, currShipPlaceY, 11, 11, BLACK, 4);
            uint16_t eraseColor;
            
            for (uint8_t i = 0; i < currCellNum; i++) {
              eraseColor = player1Board[gridY + i][gridX] == 1 ? GREEN: BLACK;
              DrawBoxesVertical(currShipPlaceX, currShipPlaceY + i * 12, 11, 11, eraseColor, 1);
            }

            DrawBoxesHorizontal(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
            shipDirection = 0;
          }
          
          //shipDirection = !shipDirection;
          pressedAlready = 1;
        }
        if (!buttonOne && pressedAlready) {
          pressedAlready = 0;
        }
      }

      if (screenCLEARED == 0) {
        SetCSToLow_display_two(); //turn on communication for display two
        SetCSToHigh_display_one(); //turn off communication for display one
        clear_whole_screen();

        SetCSToLow_display_one();  // turn on communication for display one
        SetCSToHigh_display_two(); // turn off communication for display two
        
        clear_whole_screen();

        screenCLEARED = 1;
      }
      
      DisplayP1Board();
      
      
      SetCSToLow_display_two(); //turn on communication for display two
      SetCSToHigh_display_one(); //turn off communication for display one

      DrawString(95, 110, "CREATE BOARD", 0xFFFF, 0x0000);

      SetCSToLow_display_one();  // turn on communication for display one
      SetCSToHigh_display_two(); // turn off communication for display two

      DrawString(95, 70, "WAITING FOR", 0xFFFF, 0x0000);

      if (opponentTextCounter == 0) DrawString(90, 55, "OPPONENT.  ", 0xFFFF, 0x0000);
      if (opponentTextCounter == 1) DrawString(90, 55, "OPPONENT.. ", 0xFFFF, 0x0000);
      if (opponentTextCounter == 2) {
        DrawString(90, 55, "OPPONENT...", 0xFFFF, 0x0000);
        opponentTextCounter = 0;
      }
      else {
        opponentTextCounter++;
      }

      SetCSToLow_display_two(); //turn on communication for display two
      SetCSToHigh_display_one(); //turn off communication for display one

      if (shipDirection == 0) {
        DrawBoxesHorizontal(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
      }
      else {
        DrawBoxesVertical(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
      }
      //DrawFilledBox(currShipPlaceX, currShipPlaceY, 11, 11, BLUE);
      if (
        (joyDirection != 4) && 
        !((currShipPlaceX == 102) && (joyDirection == 3)) &&  // x left
        !((currShipPlaceY == 2) && (joyDirection == 0)) && // y down

        !((currShipPlaceX == (54 - (12 *(4 - currCellNum)))) && (joyDirection == 2) && (shipDirection == 0)) &&  // x right horiz
        !((currShipPlaceX == 18) && (joyDirection == 2) && (shipDirection == 1)) && //x right verti
        
        !((currShipPlaceY == 86) && (joyDirection == 1) && (shipDirection == 0)) && // y up horiz
        !((currShipPlaceY == (50 - (12 *(currCellNum - 4)))) && (joyDirection == 1) && (shipDirection == 1)) //y up vertical
      ) {
        //MoveBox(currShipPlaceX, currShipPlaceY, 11 ,11 , BLUE, joyDirection);
        updateGridPositions(currShipPlaceX,currShipPlaceY);
        MoveLongBox(currShipPlaceX, currShipPlaceY, 11 , 11 , BLUE, currCellNum, joyDirection, shipDirection, player1Board); 
      }
      
      //serial_println(joystick_button_pressed);
      if (joystick_button_pressed) {
        updateGridPositions(currShipPlaceX,currShipPlaceY);
  
        if (CanPlaceShip(player1Board, gridX, gridY, currCellNum, shipDirection)) {
          updateGridPositions(currShipPlaceX,currShipPlaceY);

    
          
          PlaceShip(player1Board, gridX, gridY, currCellNum, shipDirection);
          PrintBoard(player1Board);
          serial_println("Ship placed!");

          currShip++;
          currCellNum = shipLengths[currShip];   // lengths of each ship;
          currShipPlaceX = 78;
          currShipPlaceY = 50;
          shipDirection = 0;
          updateGridPositions(currShipPlaceX,currShipPlaceY);
          DisplayP1BoardWithShips();

        }
        else {
          serial_println("Cannot place ship here!");
        }
      }

      

      if(restart_game == true){
        state = SCREEN_OFF;
        screen_st_curr = 7;
      }
      break;
    case P2_CREATE:
      if(!((currShipPlaceX < (54 - 12 * (4 - currCellNum))) || (currShipPlaceY > (50 + 12 * (4 - currCellNum))))) {
        updateGridPositions(currShipPlaceX,currShipPlaceY);
        if (buttonOne && !pressedAlready) {
          if (shipDirection == 0) { 
          // horizontal
            //DrawBoxesHorizontal(currShipPlaceX, currShipPlaceY, 11, 11, BLACK, 4);

            uint16_t eraseColor;
            
            for (uint8_t i = 0; i < currCellNum; i++) {
              eraseColor = player2Board[gridY][gridX + i] == 1 ? GREEN: BLACK;
              DrawBoxesHorizontal(currShipPlaceX - i * 12, currShipPlaceY, 11, 11, eraseColor, 1);
            }

            DrawBoxesVertical(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
            shipDirection = 1;
          } else { 
          // vertical
            //DrawBoxesVertical(currShipPlaceX, currShipPlaceY, 11, 11, BLACK, 4);
            uint16_t eraseColor;
            
            for (uint8_t i = 0; i < currCellNum; i++) {
              eraseColor = player2Board[gridY + i][gridX] == 1 ? GREEN: BLACK;
              DrawBoxesVertical(currShipPlaceX, currShipPlaceY + i * 12, 11, 11, eraseColor, 1);
            }

            DrawBoxesHorizontal(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
            shipDirection = 0;
          }
          
          //shipDirection = !shipDirection;
          pressedAlready = 1;
        }
        if (!buttonOne && pressedAlready) {
          pressedAlready = 0;
        }
      }

      if (screenCLEARED == 0) {
        SetCSToLow_display_one();  // turn on communication for display one
        SetCSToHigh_display_two(); // turn off communication for display two

        clear_whole_screen();

        
        SetCSToLow_display_two(); //turn on communication for display two
        SetCSToHigh_display_one(); //turn off communication for display onee
        clear_whole_screen();

        screenCLEARED = 1;
      }
      
      DisplayP2Board();
      
      
      SetCSToLow_display_one();  // turn on communication for display one
      SetCSToHigh_display_two(); // turn off communication for display two
      DrawString(95, 110, "CREATE BOARD", 0xFFFF, 0x0000);

      
      SetCSToLow_display_two(); //turn on communication for display two
      SetCSToHigh_display_one(); //turn off communication for display one
      DrawString(95, 70, "WAITING FOR", 0xFFFF, 0x0000);

      if (opponentTextCounter == 0) DrawString(90, 55, "OPPONENT.  ", 0xFFFF, 0x0000);
      if (opponentTextCounter == 1) DrawString(90, 55, "OPPONENT.. ", 0xFFFF, 0x0000);
      if (opponentTextCounter == 2) {
        DrawString(90, 55, "OPPONENT...", 0xFFFF, 0x0000);
        opponentTextCounter = 0;
      }
      else {
        opponentTextCounter++;
      }

      SetCSToLow_display_one();  // turn on communication for display one
      SetCSToHigh_display_two(); // turn off communication for display two

      if (shipDirection == 0) {
        DrawBoxesHorizontal(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
      }
      else {
        DrawBoxesVertical(currShipPlaceX, currShipPlaceY, 11, 11, BLUE, currCellNum);
      }
      //DrawFilledBox(currShipPlaceX, currShipPlaceY, 11, 11, BLUE);
      if (
        (joyDirection != 4) && 
        !((currShipPlaceX == 102) && (joyDirection == 3)) &&  // x left
        !((currShipPlaceY == 2) && (joyDirection == 0)) && // y down

        !((currShipPlaceX == (54 - (12 *(4 - currCellNum)))) && (joyDirection == 2) && (shipDirection == 0)) &&  // x right horiz
        !((currShipPlaceX == 18) && (joyDirection == 2) && (shipDirection == 1)) && //x right verti
        
        !((currShipPlaceY == 86) && (joyDirection == 1) && (shipDirection == 0)) && // y up horiz
        !((currShipPlaceY == (50 - (12 *(currCellNum - 4)))) && (joyDirection == 1) && (shipDirection == 1)) //y up vertical
      ) {
        //MoveBox(currShipPlaceX, currShipPlaceY, 11 ,11 , BLUE, joyDirection);
        updateGridPositions(currShipPlaceX,currShipPlaceY);
        MoveLongBox(currShipPlaceX, currShipPlaceY, 11 ,11 , BLUE, currCellNum, joyDirection, shipDirection, player2Board); 
      }
      
      //serial_println(joystick_button_pressed);
      if (joystick_button_pressed) {
        updateGridPositions(currShipPlaceX,currShipPlaceY);
  
        if (CanPlaceShip(player2Board, gridX, gridY, currCellNum, shipDirection)) {
          updateGridPositions(currShipPlaceX,currShipPlaceY);

    
          
          PlaceShip(player2Board, gridX, gridY, currCellNum, shipDirection);
          PrintBoard(player2Board);
          serial_println("Ship placed!");

          currShip++;
          currCellNum = shipLengths[currShip];   // lengths of each ship;
          currShipPlaceX = 78;
          currShipPlaceY = 50;
          shipDirection = 0;
          updateGridPositions(currShipPlaceX,currShipPlaceY);
          DisplayP2BoardWithShips();

        }
        else {
          serial_println("Cannot place ship here!");
        }
      }

      

      if(restart_game == true){
        state = SCREEN_OFF;
        screen_st_curr = 7;
      }
      break;
    case GAME_STARTING:
      if (screenCLEARED == 0) {
        SetCSToLow_display_two(); //turn on communication for display two
        SetCSToHigh_display_one(); //turn off communication for display one
        clear_whole_screen();

        SetCSToLow_display_one();  // turn on communication for display one
        SetCSToHigh_display_two(); // turn off communication for display two
        
        clear_whole_screen();

        screenCLEARED = 1;
      }
      break;
    case SCREEN_OFF:
      //clear_whole_screen();
      turn_gameOff();
      screenCLEARED = 0;
      //if(restart_game == false){
        state = SCREEN_START;
        restart_game = false;
        screen_st_curr = 1;
      //}
      break;
  }
  
  return state;
}

int Tick_passive_buzzer(int state) {
  switch(state) {
    case PASSIVE_BUZZER_START:
      if (screen_st_curr != 1) {
        state = PASSIVE_BUZZER_WAIT;
        tone_step = 0;
      }
      break;
    case PASSIVE_BUZZER_WAIT:
      if (screen_st_curr == 1) {
        state = PASSIVE_BUZZER_START;
        passive_buzzer_init();
      }
      break;
  }

  switch(state) {

    case PASSIVE_BUZZER_START:
      
      current_icr = F_CPU / (8 * noteFreq[song2[tone_step]]) - 1;
      ICR1 = current_icr;
      OCR1A = 20; 
      tone_step++;
      if(tone_step >= 64) tone_step = 0;
         
      break;

    case PASSIVE_BUZZER_WAIT:
      TCCR1A = 0;
      TCCR1B = 0;
      //TIMSK2 = 0; // Disable Timer2 interrupt DONT DO THIS AS IT WILL DISABLE ALL TIMERS AND MESS WITH THE PROGRAM
      tone_step=0;
      play_buzzer = false; 

      
      break;
    }

    return state;
}


bool remote_pressed = 0;
int IR_Remote_Tick(int state) {
  switch(state) {
    case IR_REMOTE_START:
      state = IR_REMOTE_READ;
      break;

    case IR_REMOTE_READ:

      IRdecode(&results);
      
      if(results.value == 16753245 && power_button == false){
        //power_button = true;
       // turngame_backon = false;
        restart_game = true;
        results.value = 0;
      }
      
      if(results.value == -1 /*&& power_button == true*/){ // make a bool that checks if the power button was pressed prior to this aka 16753245
        //power_button = false;
        //turngame_backon = true;
        restart_game = true;
        results.value = 0;
      }
      //IRresume();
      //serial_println(results.value);
      state = IR_REMOTE_READ_2;
      break;

    case IR_REMOTE_READ_2:
      IRresume();
      state = IR_REMOTE_READ;
      break;
  }
  return state;
}
  

int Joystick_Tick(int state) {
  unsigned short x = ADC_read(2);  
  unsigned short y = ADC_read(3); 
  joystick_button_pressed = !(PINC >> 4 & 0x01); 

  switch (state) {
    case JOYSTICK_START:
      state = JOYSTICK_READ;
      break;

    case JOYSTICK_READ:
      state = JOYSTICK_READ;
      break;

    default:
      state = JOYSTICK_READ;
      break;
  }

  switch (state) {
    case JOYSTICK_READ:
    up = 0;
    down = 0;
    left = 0;
    right = 0;  

    if (x > 700) {        //right
        joyDirection = 2; 
        right = 1;       
      }
      else if (x < 300) {
        joyDirection = 3;     //left  
        left = 1; 
      }
      else if (y > 700) {
        joyDirection = 1;   //up   
        up = 1; 
      }
      else if (y < 300) {
        joyDirection = 0;    //down   
        down = 1; 
      }
      else {
        joyDirection = 4;        
      }
      break;
  }

  return state;
}







int main(void) {

  ADC_init();   // initializes ADC
  IRinit(&DDRC, &PINC, 1);
  serial_init(9600);
  
  passive_buzzer_init();

  DDRB = 0xFF; PORTB = 0x00; // PORTB are outputs 
  DDRD = 0xFF; PORTD = 0x00; // PORTD are outputs 
  DDRC = 0x00; PORTC = 0xFF; // PORTC are inputs 

  SPI_INIT();
  ST7735_init();


  unsigned char i = 0;
  
  tasks[i].state = SCREEN_START;
  tasks[i].period = screen_task_period;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &Screen_Tick;
  ++i;
  
  tasks[i].state = PASSIVE_BUZZER_START;
  tasks[i].period = passive_buzzer_task_period;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &Tick_passive_buzzer;
  ++i;
  
  tasks[i].state = IR_REMOTE_START;
  tasks[i].period = IR_remote_task_period;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &IR_Remote_Tick;
  ++i;
  
  tasks[i].state = JOYSTICK_START;
  tasks[i].period = joystick_task_period;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &Joystick_Tick;
  ++i;

  TimerSet(GCD_PERIOD);
  TimerOn();

  while (1) {}
  return 0;
}