#include <stdint.h>
#include <delay.h>
#include <io.h>

#define COLS 8
#define BUTTONS_COUNT 3
#define BUTTON_STATE_HOLD     0x00
#define BUTTON_STATE_RELEASED 0x01
#define BUTTON_STATE_PRESSED  0x02
#define BUTTON_STATE_IDLE     0x03
#define DIGITS_COUNT 10

const uint8_t framesCount[6] = {14, 22, DIGITS_COUNT, DIGITS_COUNT, DIGITS_COUNT, 90};
// column rendering delay is 2ms, there is 8 columns
// it takes 16ms for full frame so each delayCount is 16ms
// 32 is half second, 63 is one second
// 32 * 16 = 512ms
// 63 * 16 = 1008ms
const uint8_t framesDelay[6] = {32, 32, 63, 63, 63, 32};
const uint8_t digits[DIGITS_COUNT][3] = {
    { /* 0 */  0xE0 ,0xEE, 0xE0 },
    { /* 1 */  0xED ,0xE0, 0xEF },
    { /* 2 */  0xE2 ,0xEA, 0xE8 },
    { /* 3 */  0xEA ,0xEA, 0xE0 },
    { /* 4 */  0xF8 ,0xFB, 0xE0 },
    { /* 5 */  0xE8 ,0xEA, 0xE2 },
    { /* 6 */  0xE0 ,0xEA, 0xE2 },
    { /* 7 */  0xFE ,0xFA, 0xE0 },
    { /* 8 */  0xE0 ,0xEA, 0xE0 },
    { /* 9 */  0xE8 ,0xEA, 0xE0 }

};    
uint16_t buttonDelayCount[BUTTONS_COUNT];
uint8_t buttonLongPress[BUTTONS_COUNT];
uint8_t buttonState[BUTTONS_COUNT];
uint8_t rotated_numbers[DIGITS_COUNT][COLS];
    
void DisplayRefresh(uint8_t mode, uint8_t step);
void HardwareInit(void);
void BuildRotatedNumbers(void);
void UpdateButton(uint8_t buttonIndex);
uint8_t isIdle(uint8_t buttonIndex);
uint8_t ReadButtonState(uint8_t buttonPinIndex);
uint8_t Mode_SingleCol(uint8_t step, uint8_t column);
uint8_t Mode_SingleDotOrbit(uint8_t step, uint8_t column);
uint8_t Mode_ScrollNumber(uint8_t step, uint8_t column);
uint8_t DrawDigit(uint8_t digit, uint8_t column, uint8_t leftEdge);


void main(void)
{
    uint8_t i;
    uint8_t delayCount = 0;
    uint8_t step = 0;
    uint8_t mode = 1;
    uint8_t prevMode = mode;
    uint8_t longPressed1, longPressed2, longPressed3;
    uint8_t allIdle;
    
    HardwareInit();
    BuildRotatedNumbers();  
    
    while(1)
    {  
        // detect mode change
        for (i = 0; i < BUTTONS_COUNT; i++)
        {
            UpdateButton(i);
        }

        longPressed1 = buttonLongPress[0];
        longPressed2 = buttonLongPress[1];
        longPressed3 = buttonLongPress[2];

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

        // resets after mode change
        if (mode != prevMode)
        {
            prevMode = mode;
            delayCount = 0; 
            step = (mode == 6) ? 2 : 0;
        }
         
        // show on dot matrix
        DisplayRefresh(mode, step);
        
        delayCount++; 
        if (delayCount >= framesDelay[mode-1])
        {
            step++;
            delayCount = 0;
        }   
        if (step >= framesCount[mode - 1]) { step = 0; }
    }
}


void DisplayRefresh(uint8_t mode, uint8_t step)
{
    uint8_t column, leftEdge;
    
    for (column = 0; column < COLS; column++)
    {    
        PORTD = 0xFF;
        PORTC = 1 << column;

        switch (mode)
        {
            case 1:
                PORTD = Mode_SingleCol(step, column);
                break;
            case 2:
                PORTD = Mode_SingleDotOrbit(step, column);
                break;
            case 3:
                leftEdge = 2;
                PORTD = DrawDigit(step, column, leftEdge); 
                break;
            case 4:
                leftEdge = 2;
                PORTD = ~DrawDigit(step, column, leftEdge) | 0xE0;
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


void HardwareInit(void)
{
    uint8_t i;
    
    // configure register C and D as output
    DDRC = 0xFF;
    DDRD = 0xFF;
    PORTC = 0;
    PORTD = 0xFF;

    // init buttons
    for (i = 0; i < BUTTONS_COUNT; i++)
    {
        buttonDelayCount[i] = 0;
        buttonLongPress[i] = 0;
        buttonState[i] = BUTTON_STATE_IDLE;
    }
    // configure first 3 pins of register A as inputs
    DDRA &= ~((1 << 0) | (1 << 1) | (1 << 2));
    // enable pull-up resistors
    PORTA |= ((1 << 0) | (1 << 1) | (1 << 2));
}


void UpdateButton(uint8_t buttonIndex)
{
    buttonState[buttonIndex] = ReadButtonState(buttonIndex);
    // increment on hold
    if (buttonState[buttonIndex] == BUTTON_STATE_HOLD)
    {
        buttonDelayCount[buttonIndex]++;
    }
    // flag long press and reset counter
    if (buttonState[buttonIndex] == BUTTON_STATE_RELEASED)
    {
        if (buttonDelayCount[buttonIndex] >= 63)
        {
            buttonLongPress[buttonIndex] = 1;
        }
        buttonDelayCount[buttonIndex] = 0;
    }
}


uint8_t ReadButtonState(uint8_t buttonPinIndex)
{
    // 2-bit memory for storing current state (bit 0) and previous state (bit 1)
    static uint8_t state[BUTTONS_COUNT] = {BUTTON_STATE_IDLE, BUTTON_STATE_IDLE, BUTTON_STATE_IDLE};
    state[buttonPinIndex] <<= 1;
    state[buttonPinIndex] |= !!(PINA & (1 << buttonPinIndex)) & (1 << 0);
    state[buttonPinIndex] &= 0x03;
    return state[buttonPinIndex];
}


uint8_t isIdle(uint8_t buttonIndex)
{
    return (buttonState[buttonIndex] == BUTTON_STATE_IDLE);
}


void BuildRotatedNumbers(void)
{
    uint8_t step, col, bitPosition;

    for (step = 0; step < framesCount[4]; step++)
    {
        for (col = 0; col < COLS; col++)
        {
            rotated_numbers[step][col] = 0xFF;
        }
    }  

    // Calculate rotated array
    for (step = 0; step < framesCount[4]; step++)
    {
        for (col = 0; col < COLS; col++)
        {
            for (bitPosition = 0; bitPosition < COLS; bitPosition++)
            {
                uint8_t newCol = (7 - bitPosition) - 1;
                uint8_t newBit = col - 2;  
                uint8_t origBit = !!(digits[step][col] & (1 << bitPosition)); // read original bit value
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
    
    if (step < COLS)
    {
        position = 7 - step;
    }  
    else
    {
        position = step % 7;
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
        dotColumn = 7 - step;
    }
    else if (step < 12)
    {  
        dotRow = step - 7;
        dotColumn = 0;    
    }
    else if (step < 19)
    {  
        dotRow = 4;
        dotColumn = step % 11;    
    }
    else
    {  
        dotRow = framesCount[1] - step;
        dotColumn = 7;    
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
    uint8_t digit = step / 9;
    uint8_t offset = step % 9;
    int8_t newCol = column + (5 - offset);

    uint8_t result = 0xFF;

    if (offset == 0 && digit > 0)
    {
        int8_t prevDigit = digit - 1;
        int8_t prevCol = column - 4;

        if (prevCol >= 0 && prevCol <= 7)
        {
            result &= digits[prevDigit][prevCol];
        }
    }

    if (newCol >=0 && newCol <= 7)
    {
        result &= digits[digit][newCol];
    }


    return result;
}


uint8_t DrawDigit(uint8_t digit, uint8_t column, uint8_t leftEdge)
{
    uint8_t portD = 0xFF;

    if (column >= leftEdge && column <= leftEdge + 2)
    {
        portD = digits[digit][column - leftEdge];
    }

    return portD;
}