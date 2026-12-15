#include <stdint.h>
#include <delay.h>
#include <io.h>

#define HALF_SECOND 32 // full frame takes 16ms * 32 = 512ms
#define COLS 8
#define BUTTONS_COUNT 3
#define BUTTON_STATE_HOLD     0x00
#define BUTTON_STATE_RELEASED 0x01
#define BUTTON_STATE_PRESSED  0x02
#define BUTTON_STATE_IDLE     0x03

const uint8_t stepsCount[6] = {14, 22, 10, 10, 10, 90};
const uint8_t numbers[10][8] = {
    { /* 0 */ 0xFF, 0xFF, 0xFF, 0xE0, 0xEE, 0xE0, 0xFF, 0xFF },
    { /* 1 */ 0xFF, 0xFF, 0xFF, 0xEF, 0xE0, 0xED, 0xFF, 0xFF },
    { /* 2 */ 0xFF, 0xFF, 0xFF, 0xE8, 0xEA, 0xE2, 0xFF, 0xFF },
    { /* 3 */ 0xFF, 0xFF, 0xFF, 0xE0, 0xEA, 0xEA, 0xFF, 0xFF },
    { /* 4 */ 0xFF, 0xFF, 0xFF, 0xE0, 0xFB, 0xF8, 0xFF, 0xFF },
    { /* 5 */ 0xFF, 0xFF, 0xFF, 0xE2, 0xEA, 0xE8, 0xFF, 0xFF },
    { /* 6 */ 0xFF, 0xFF, 0xFF, 0xE2, 0xEA, 0xE0, 0xFF, 0xFF },
    { /* 7 */ 0xFF, 0xFF, 0xFF, 0xE0, 0xFA, 0xFE, 0xFF, 0xFF },
    { /* 8 */ 0xFF, 0xFF, 0xFF, 0xE0, 0xEA, 0xE0, 0xFF, 0xFF },
    { /* 9 */ 0xFF, 0xFF, 0xFF, 0xE0, 0xEA, 0xE8, 0xFF, 0xFF }

};    
uint8_t rotated_numbers[10][8];
    
void DisplayRefresh(uint8_t mode, uint8_t step);
void Init(void);
uint8_t ReadButtonState(uint8_t buttonPinIndex);


void main(void)
{
    uint8_t i;
    uint8_t delayCount = 0;
    uint16_t buttonDelayCount[BUTTONS_COUNT];
    uint8_t buttonLongPress[BUTTONS_COUNT];
    uint8_t buttonState[BUTTONS_COUNT];

    uint8_t step = 0;
    uint8_t mode = 1;
    uint8_t prevMode = mode;
    
    Init();  
    
    if (mode == 6)
    {
        step = 2;
    }

    for (i = 0; i < BUTTONS_COUNT; i++)
    {
        buttonDelayCount[i] = 0;
        buttonLongPress[i] = 0;
        buttonState[i] = BUTTON_STATE_IDLE;
    }
    
    while(1)
    {  
        // mode change reset
        uint8_t i;
        uint8_t allIdle;
        
        for (i = 0; i < BUTTONS_COUNT; i++)
        {
            buttonState[i] = ReadButtonState(i);
            if (buttonState[i] == BUTTON_STATE_HOLD)
            {
                buttonDelayCount[i]++;
            }
            if (buttonState[i] == BUTTON_STATE_RELEASED)
            {
                if (buttonDelayCount[i] >= 63)
                {
                    buttonLongPress[i] = 1;
                }
                buttonDelayCount[i] = 0;
            }
        }
        
        allIdle = (buttonState[0] == BUTTON_STATE_IDLE)
                       && (buttonState[1] == BUTTON_STATE_IDLE)
                       && (buttonState[2] == BUTTON_STATE_IDLE);
        

        // update mode
        if (buttonLongPress[0] && buttonLongPress[1])
        {
            mode = 5;
            buttonLongPress[0] = 0;
            buttonLongPress[1] = 0;
        }
        else if (buttonLongPress[0] && buttonLongPress[2])
        {
            mode = 6;
            buttonLongPress[0] = 0;
            buttonLongPress[2] = 0;
        }
        else if (buttonLongPress[0] && allIdle) { mode = 2; buttonLongPress[0] = 0; }
        else if (buttonLongPress[1] && allIdle) { mode = 3; buttonLongPress[1] = 0; }
        else if (buttonLongPress[2] && allIdle) { mode = 4; buttonLongPress[2] = 0; }



        

        if (mode != prevMode)
        {
            prevMode = mode;
            step = 0;
            delayCount = 0; 
            if (mode == 6)
            {
                step = 2;
            }
        }
        DisplayRefresh(mode, step);
        delayCount++; 
        if (delayCount >= HALF_SECOND)
        { 
            delayCount = 0;
            step++;
        }
        if (step >= stepsCount[mode - 1])
        {
            step = 0;
        }
    }
}


void DisplayRefresh(uint8_t mode, uint8_t step)
{
    uint8_t column;
    
    for (column = 0; column < COLS; column++)
    {    
        PORTD = 0xFF;
        PORTC = 1 << (7 - column);
        
        if (mode == 1)
        {    
            uint8_t position;
            
            if (step < 8)
            {
                position = step;
            }  
            else
            {
                position = stepsCount[mode - 1] - step;
            }
            
            if (position == column)
            {
                PORTD = 0xE0;
            }
            else
            {
                PORTD = 0xFF;
            }
            
            
        }
        if (mode == 2)
        {
            uint8_t dotColumn; 
            uint8_t dotRow;
        
            if (step < 8)
            {
                dotRow = 0;
                dotColumn = step;
            }
            else if (step < 12)
            {  
                dotRow = step - 7;
                dotColumn = 7;    
            }
            else if (step < 19)
            {  
                dotRow = 4;
                dotColumn = stepsCount[mode - 1] - 4 - step;    
            }
            else
            {  
                dotRow = stepsCount[mode - 1] - step;
                dotColumn = 0;    
            }
            
            if (dotColumn == column)
            {
                PORTD = ~(1 << dotRow);
            }
            else
            {
                PORTD = 0xFF;    
            }
        }
        if (mode == 3)
        {
            PORTD = numbers[step][column];    
        }
        if (mode == 4)
        {  
            PORTD = ~numbers[step][column] | 0xE0;    
        }
        if (mode == 5)
        {
            PORTD = rotated_numbers[step][column];   
        }
        if (mode == 6)
        {   
            int8_t digit = step / 9;
            int8_t offset = step % 9;
            int8_t newCol = column + (5 - offset);

            uint8_t result = 0xFF;

            if (offset == 0 && digit > 0)
            {
                int8_t prevDigit = digit - 1;
                int8_t prevCol = column - 4;

                if (prevCol >= 0 && prevCol <= 7)
                {
                    result &= numbers[prevDigit][prevCol];
                }
            }

            if (newCol >=0 && newCol <= 7)
            {
                result &= numbers[digit][newCol];
            }


            PORTD = result;
        } 
        
        delay_ms(2); 
    } 
}





uint8_t ReadButtonState(uint8_t buttonPinIndex)
{
    static uint8_t state[3] = {0x03, 0x03, 0x03};
    state[buttonPinIndex] <<= 1;
    state[buttonPinIndex] |= !!(PINA & (1 << buttonPinIndex)) & (1 << 0);
    state[buttonPinIndex] &= 0x03;
    return state[buttonPinIndex];
}


void Init(void)
{
    uint8_t step, col, bitPosition;
    
    // configure register C and D as output
    DDRC = 0xFF;
    DDRD = 0xFF;
    PORTC = 0;
    PORTD = 0xFF;

    // Buttons
    // configure first 3 pins of register A as inputs
    DDRA &= ~((1 << 0) | (1 << 1) | (1 << 2));
    // enable pull-up resistors
    PORTA |= ((1 << 0) | (1 << 1) | (1 << 2));



    
    for (step = 0; step < stepsCount[4]; step++)
    {
        for (col = 0; col < COLS; col++)
        {
            rotated_numbers[step][col] = 0xFF;
        }
    }  

    // Calculate rotated array
    for (step = 0; step < stepsCount[4]; step++)
    {
        for (col = 0; col < COLS; col++)
        {
            for (bitPosition = 0; bitPosition < 8; bitPosition++)
            {
                uint8_t newCol = (7 - bitPosition) - 1;
                uint8_t newBit = col - 2;  
                uint8_t origBit = !!(numbers[step][col] & (1 << bitPosition)); // read original bit value
                if (bitPosition > 6) continue;
                if (col < 2) continue;
                
                if (origBit == 0)
                {
                    rotated_numbers[step][newCol] &= ~(1 << newBit); // set new bit position
                }
                                               
            }    
        }    
    }

    

}