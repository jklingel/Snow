// snow.c - Let snowflakes fall down the screen in text mode
// Jan Klingel, 12/30/2026
// Version 1.3, written for the Commodore 64 and Oscar64 C compiler

#include <stdio.h>  // printf()
#include <stdlib.h> // srand()
#include <time.h>   // clock()
#include <stdint.h> // unit8_t
#include <string.h> // memset()
#include <c64/vic.h>     // For the VIC II, VCOL
#include <c64/sprites.h> // For the sprite

#define SCRBASE      ((char*)0x0400) // Base address of screen memory
#define COLBASE      ((char*)0xD800) // Base address of color memory
#define BG_COLOR     ((char*)0xD021) // Background color
#define BORDER_COLOR ((char*)0xD020) // Border color
#define TEXT_COLOR   ((char*)0x0286) // Text color
#define SPRITE_PRIO  ((char*)0xD01B) // Sprite priority register
#define SNOW 42     // PETSCII code for snowflakes
#define SPACE 32    // PETSCII code for space
#define MAXCOL 40   // Number of columns
#define MAXROW 24   // Number of rows

// Global variables
unsigned int wind;        // Wind, 1=yes, 0=no
unsigned int slowdown;    // Speed of snowflakes (0..60)
unsigned int snowvol;     // Amount of snowflakes (1..10)
unsigned int sledx = 50;  // Initial x position of sled
unsigned int sledy = 250; // initial y position of sled

// The moon sprite
// 63 bytes of sprite bitmap data (24x21 pixels) + 1 padding byte
const byte sprite_moon[64] = {
  0x00,0x3C,0x00,0x00,0xFF,0x00,0x03,0xFF,
  0xC0,0x0C,0x3F,0xE0,0x00,0x1F,0xF0,0x00,
  0x0F,0xF8,0x00,0x07,0xFC,0x00,0x03,0xFE,
  0x00,0x03,0xFE,0x00,0x03,0xFE,0x00,0x03,
  0xFE,0x00,0x03,0xFE,0x00,0x03,0xFE,0x00,
  0x03,0xFE,0x00,0x07,0xFE,0x00,0x0F,0xFC,
  0x00,0x1F,0xF8,0x03,0xFF,0xF0,0x01,0xFF,
  0xE0,0x00,0xFF,0x80,0x00,0x3E,0x00,0x07
  // 64th padding byte
};

// The sled sprite
const byte sprite_sled[64] = {
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x0C,0x00,0x00,0x30,0x00,
  0x00,0x58,0x00,0x00,0x5E,0x01,0x80,0x0C,
  0x01,0x86,0x18,0x00,0xF2,0x7F,0x06,0xFB,
  0xA9,0x0F,0x2E,0x38,0x1F,0xAA,0x28,0x3F,
  0xBA,0x20,0x3F,0x4C,0x00,0x3E,0x30,0x00,
  0x1C,0xC0,0x00,0x03,0x00,0x00,0x0C,0x00,
  0x00,0x30,0x00,0x00,0x00,0x00,0x00,0x0
};

// The house sprite
const byte sprite_house[64] = {
  0x00,0x18,0x00,0x07,0x3C,0x00,0x07,0x7E,
  0x00,0x07,0xFF,0x00,0x07,0xE7,0x80,0x07,
  0xE7,0xC0,0x07,0xFF,0xE0,0x0F,0xFF,0xF0,
  0x1F,0xFF,0xF8,0x3F,0xFF,0xFC,0x08,0x00,
  0x10,0x0F,0xFF,0xF0,0x08,0x00,0x10,0x0F,
  0xFF,0xF0,0x0C,0x49,0x10,0x0C,0x79,0xF0,
  0x0C,0x49,0x10,0x0C,0x7F,0xF0,0x0C,0x40,
  0x10,0x0C,0x7F,0xF0,0x0F,0xFF,0xF0,0x0A
};

// Function declarations (Oscar64 does not need them)
void rseed(void);
int random(int rmax, int shift);
void sleep_seconds(uint8_t seconds);
void sleep_jiffies(uint8_t jiffies);
int set_user_variables(void);
void init_moon(void);
void init_sled(void);
void init_house(void);

// rseed() - seed random number generator
void rseed(void) {
  srand((unsigned) clock());
}

// random() - Without a shift, generate random number between 0 and rmax-1
// Either subtract a shift value like 1 or provide 0 for no shift
// I.e. rand() % 3 -0 creates values between 0 and 2
//      rand() % 3 -1 creates values between -1 and 1
int random(int rmax, int shift) {
  return(rand() % rmax - shift);
}

// sleep_jiffies() - Delays for a given number of jiffies
// (1 jiffy = 1/60th second)
// Note: Safe for delays up to 255 jiffies (~4.25 seconds)
void sleep_jiffies(uint8_t jiffies) {
  volatile uint8_t *jiffy_low = (volatile uint8_t *)0xA2;
  uint8_t target = *jiffy_low + jiffies;
  while (*jiffy_low != target) {
    // Busy wait
  }
}

// sleep_seconds() - Delays for a given number of seconds
// Note that the Oscar64 compiler eliminates empty for-loops like in
//   for(unsigned i=0;i<1000;i++);
// even if no optimization is used
void sleep_seconds(uint8_t seconds) {
  while (seconds > 0) {
    sleep_jiffies(60);
    seconds--;
  }
}

// set_user_variables() - Set the user definable variables
int set_user_variables(void) {
  printf("%cSnow - Winter snow generator\n\n", 147);
  printf("Enter wind, 0 = no, 1 = yes: ");
  scanf("%u", &wind);
  if(wind != 0 && wind != 1)
    return(1); // Note that Oscar64 does not exit cleanly to BASIC
    // using exit(1)
  printf("\nEnter amount of snow\n");
  printf("  (1..10, 10 is a heavy snow storm): ");
  scanf("%u", &snowvol);
  if(snowvol < 1 || snowvol > 10)
    return(1);
  printf("\nEnter snowflake speed\n");
  printf("  (0..60, 60 is very slow): ");
  scanf("%u", &slowdown);
  if(slowdown < 0 || slowdown > 60)
    return(1);
  return(0);
}

// init_moon()
void init_moon(void) {
  // 1. Copy sprite data to a 64-byte aligned address in VIC Bank 0
  // ($0380 = block 14)
  memcpy((void *)0x0380, sprite_moon, 64);

  // 2. Initialize the sprite library with the address of Screen RAM
  // Do this only once for all sprites
  spr_init(SCRBASE);

  // 3. Configure and display Sprite 0 (moon)
  spr_set(
    0,          // Sprite index (0..7)
    true,       // Visible (true/false)
    300,        // X coordinate (0..511)
    80,         // Y coordinate (0..255)
    14,         // Image block index (0x0380 / 64 = 14)
    VCOL_YELLOW, // Color
    false,      // Multicolor mode
    false,      // Expand X (double width)
    false       // Expand Y (double height)
  );
  *SPRITE_PRIO = *SPRITE_PRIO | 1; // Put sprite in background
}

// init_sled() - init sprite 1 in block 15 (0x03c0)
void init_sled(void) {
  memcpy((void *) 0x03c0, sprite_sled, 64);
  spr_set(
    1,          // Sprite index (0..7)
    true,       // Visible (true/false)
    sledx,      // X coordinate (0..511)
    sledy,      // Y coordinate (0..255)
    15,         // Image block index (0x03c0 / 64 = 15)
    VCOL_CYAN,  // Color
    false,      // Multicolor mode
    false,      // Expand X (double width)
    false       // Expand Y (double height)
  );
}

// init_house() - init sprite 2 in block 13 (0x0340)
void init_house(void) {
  memcpy((void *) 0x0340, sprite_house, 64);
  spr_set(
    2,          // Sprite index (0..7)
    true,       // Visible (true/false)
    150,        // X coordinate (0..511)
    193,        // Y coordinate (0..255)
    13,         // Image block index
    VCOL_ORANGE, // Color
    false,      // Multicolor mode
    true,      // Expand X (double width)
    true       // Expand Y (double height)
  );
  *SPRITE_PRIO = *SPRITE_PRIO | 4; // Put sprite in background
}

// main()
int main(void) {
  // Local variables
  char cells[MAXROW][MAXCOL] = {0};
  unsigned int r = 0; // Random column for snowflakes in row 1
  int w = 0;          // Random wind factor

  printf("%c", 0x0E);   // Switch to small/capital letter char table
  if(set_user_variables() == 1) { // Set the user definable variables
    printf("\nError: Invalid input!\n");
    return(1);
  }

  // Set color
  *BORDER_COLOR = VCOL_BLACK; // Black border color
  *BG_COLOR = VCOL_BLACK;     // Black background color
  *TEXT_COLOR = VCOL_GREEN;   // Green text

  memset(SCRBASE, SPACE, 1000); // Clear screen memory
  memset(COLBASE, 1, 1000);     // Set screen text color to white
  init_moon();                  // Init sprite 0 (the moon)
  init_sled();                  // Init sprite 1 (the sled)
  init_house();                 // Init sprite 2 (the house)

  rseed(); // Seed the random number generator once

  // Print banner text
  *(char *)0xD3 = 0;  // Cursor position - column
  *(char *)0xD6 = 0; // Cursor position - row
  // Call PLOT kernel function to position cursor
  // Note that real address must be given here, a precompiler substitution
  // is not working ("error 3027: Invalid assembler operand")
  __asm {
    jsr 0xE510 // Calls machine language routine (SYS)
  }
  printf("%c%c% Merry Christmas! Jan Klingel 2026 %c%c",
    0xC0, 0xC0, 0xC0, 0xC0);

  // Loop until key pressed
  while(1) {
    // Clear row 1
    for(unsigned col=0;col<MAXCOL;col++)
      cells[1][col] = SPACE;

    // Set random snowflakes in row 1
    for(unsigned i=0;i<snowvol;i++) {
      r = random(MAXCOL, 0);
      cells[1][r] = SNOW;
      *(SCRBASE + MAXCOL + r) = SNOW;
    }

    // Move all snowflakes in cells one row down
    for(unsigned row=MAXROW-1;row>1;row--) {
      for(unsigned col=0;col<MAXCOL;col++) {
        if(cells[row-1][col] == SNOW) {
          cells[row-1][col] = 0;
          if(wind == 1 && row < MAXROW-1)
            w = random(3, 1);
          else
            w = 0;
          cells[row][col+w] = SNOW;
        }
      }
    }

    // Redraw the screen
    for(unsigned row=1;row<MAXROW;row++) {
      for(unsigned col=0;col<MAXCOL;col++) {
        if(cells[row][col] == SNOW)
          *(SCRBASE + MAXCOL*row + col) = SNOW;
        else
          *(SCRBASE + MAXCOL*row + col) = SPACE;
      }
    }

    // Move sled
    sledx += 5;
    sledy += -2;
    spr_move(1,sledx,sledy);

    // Slow down the fall of snowflakes
    sleep_jiffies(slowdown);

    // 64 = 'No key pressed'
    // 0xC5 = keyboard matrix register */
    if(*((char*) 0xC5) != 64)
      break;
  }

  // Clean up after key press
  spr_show(0, false); // Switch off sprite 0 (the moon)
  spr_show(1, false); // Switch off sprite 1 (the sled)
  spr_show(2, false); // Switch off sprite 2 (the house)
  printf("%c%c", 147, 0x8E); // Switch to capital letters/graphic symbols
  *BORDER_COLOR = VCOL_LT_BLUE; // Light Blue border (14)
  *BG_COLOR = VCOL_BLUE;        // Dark blue background (6)
  *TEXT_COLOR = VCOL_LT_BLUE;   // Light blue text (14)
  return(0);
}

