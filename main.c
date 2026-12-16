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
static uint16_t buttonDelayCount[BUTTONS_COUNT];
static uint8_t buttonLongPress[BUTTONS_COUNT];
static uint8_t buttonState[BUTTONS_COUNT];
    
void DisplayRefresh(uint8_t mode, uint8_t step);
void HardwareInit(void);
void BuildRotatedNumbers(void);
void UpdateButton(uint8_t buttonIndex);
uint8_t isLongPress(uint8_t buttonIndex);
uint8_t isIdle(uint8_t buttonIndex);
uint8_t ReadButtonState(uint8_t buttonPinIndex);
uint8_t Mode_SingleCol(uint8_t step, uint8_t column);
uint8_t Mode_SingleDotOrbit(uint8_t step, uint8_t column);
uint8_t Mode_ScrollNumber(uint8_t step, uint8_t column);


void main(void)
{
    uint8_t i;
    uint8_t delayCount = 0;
    uint8_t step = 0;
    uint8_t mode = 1;
    uint8_t prevMode = mode;
    
    HardwareInit();
    BuildRotatedNumbers();  
    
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
        uint8_t longPressed1, longPressed2, longPressed3;
        
        for (i = 0; i < BUTTONS_COUNT; i++)
        {
            UpdateButton(i);
        }

        longPressed1 = isLongPress(0);
        longPressed2 = isLongPress(1);
        longPressed3 = isLongPress(2);

        allIdle = isIdle(0) && isIdle(1) && isIdle(2);
        

        // update mode
        if (longPressed1 && longPressed2)
        {
            mode = 5;
            buttonLongPress[0] = 0;
            buttonLongPress[1] = 0;
        }
        else if (longPressed1 && longPressed3)
        {
            mode = 6;
            buttonLongPress[0] = 0;
            buttonLongPress[2] = 0;
        }
        else if (longPressed1 && allIdle) { mode = 2; buttonLongPress[0] = 0; }
        else if (longPressed2 && allIdle) { mode = 3; buttonLongPress[1] = 0; }
        else if (longPressed3 && allIdle) { mode = 4; buttonLongPress[2] = 0; }

        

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
        else
        {
            if (step >= stepsCount[mode - 1])
            {
                step = 0;
            }
        }
        DisplayRefresh(mode, step);
        delayCount++; 
        if ((delayCount >= HALF_SECOND) && (mode == 1 || mode == 2 || mode == 6))
        {
            step++;
            delayCount = 0;
        }
        else if ((delayCount >= (2 * HALF_SECOND)) && (mode == 3 || mode == 4 || mode == 5))
        {
            step++;
            delayCount = 0;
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

        switch (mode)
        {
            case 1:
                PORTD = Mode_SingleCol(step, column);
                break;
            case 2:
                PORTD = Mode_SingleDotOrbit(step, column);
                break;
            case 3:
                PORTD = numbers[step][column]; 
                break;
            case 4:
                PORTD = ~numbers[step][column] | 0xE0;
                break;
            case 5:
                PORTD = rotated_numbers[step][column]; 
                break;
            case 6:
                PORTD = Mode_ScrollNumber(step, column);
                break;
            default:
                PORTD = 0xFF;
                break;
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


void HardwareInit(void)
{
    
    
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



    
    

    

}


void BuildRotatedNumbers(void)
{
    uint8_t step, col, bitPosition;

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


uint8_t Mode_SingleCol(uint8_t step, uint8_t column)
{
    uint8_t position;
    
    if (step < 8)
    {
        position = step;
    }  
    else
    {
        position = stepsCount[0] - step;
    }
    
    if (position == column)
    {
        return 0xE0;
    }
    else
    {
        return 0xFF;
    }
}


uint8_t Mode_SingleDotOrbit(uint8_t step, uint8_t column)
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
        dotColumn = stepsCount[1] - 4 - step;    
    }
    else
    {  
        dotRow = stepsCount[1] - step;
        dotColumn = 0;    
    }
    
    if (dotColumn == column)
    {
        return ~(1 << dotRow);
    }
    else
    {
        return 0xFF;    
    }
}


uint8_t Mode_ScrollNumber(uint8_t step, uint8_t column)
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


    return result;
}


void UpdateButton(uint8_t buttonIndex)
{
    buttonState[buttonIndex] = ReadButtonState(buttonIndex);
    if (buttonState[buttonIndex] == BUTTON_STATE_HOLD)
    {
        buttonDelayCount[buttonIndex]++;
    }
    if (buttonState[buttonIndex] == BUTTON_STATE_RELEASED)
    {
        if (buttonDelayCount[buttonIndex] >= 63)
        {
            buttonLongPress[buttonIndex] = 1;
        }
        buttonDelayCount[buttonIndex] = 0;
    }
}


uint8_t isLongPress(uint8_t buttonIndex)
{
    return buttonLongPress[buttonIndex];
}


uint8_t isIdle(uint8_t buttonIndex)
{
    return (buttonState[buttonIndex] == BUTTON_STATE_IDLE);
}