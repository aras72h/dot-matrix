#include <stdint.h>
#include <delay.h>
#include <io.h>

#define COLS 8
#define ROWS 5
#define BUTTONS_COUNT 3
#define BUTTON_STATE_HOLD     0x00
#define BUTTON_STATE_RELEASED 0x01
#define BUTTON_STATE_PRESSED  0x02
#define BUTTON_STATE_IDLE     0x03
#define DIGITS_COUNT 10
#define MODE_BOUNCE                   0
#define MODE_SINGLE_DOT_ORBIT         1
#define MODE_DIGIT_INCREMENT          2
#define MODE_DIGIT_INCREMENT_INVERTED 3
#define MODE_DIGIT_INCREMENT_ROTATED  4
#define MODE_SCROLLING_DIGITS         5
#define LONG_PRESS_THRESHOLD 63
#define DIGIT_WIDTH 3
#define SCROLL_STEPS_PER_DIGIT 9
#define MODES_COUNT 6

const uint8_t framesCount[MODES_COUNT] = {14, 22, DIGITS_COUNT, DIGITS_COUNT, DIGITS_COUNT, 90};
// column rendering delay is 2ms, there is 8 columns
// it takes 16ms for full frame so each delayCount is 16ms
// 32 is half second, 63 is one second
// 32 * 16 = 512ms
// 63 * 16 = 1008ms
const uint8_t framesDelay[MODES_COUNT] = {32, 32, 63, 63, 63, 32};
const uint8_t digits[DIGITS_COUNT][DIGIT_WIDTH] = {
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
uint8_t buttonLongPress[BUTTONS_COUNT];
uint8_t buttonState[BUTTONS_COUNT];
uint16_t buttonDelayCount[BUTTONS_COUNT];
    
void DisplayRefresh(uint8_t mode, uint8_t step);
void HardwareInit(void);
void Button_Update(uint8_t buttonIndex);
uint8_t IsIdle(uint8_t buttonIndex);
uint8_t Button_ReadState(uint8_t buttonPinIndex);
uint8_t Mode_Bounce(uint8_t step, uint8_t column);
uint8_t Mode_SingleDotOrbit(uint8_t step, uint8_t column);
uint8_t Mode_ScrollNumber(uint8_t step, uint8_t column);
uint8_t Mode_RotatedNumber(uint8_t step, uint8_t column);
uint8_t DrawDigit(uint8_t digit, uint8_t column, int8_t leftEdge);


void main(void)
{
    uint8_t i;
    uint8_t delayCount = 0;
    uint8_t step = 0;
    uint8_t mode = MODE_BOUNCE;
    uint8_t prevMode = mode;
    uint8_t longPressed1, longPressed2, longPressed3;
    uint8_t allIdle;
    
    HardwareInit();
    
    while(1)
    {  
        // detect mode change
        for (i = 0; i < BUTTONS_COUNT; i++)
        {
            Button_Update(i);
        }

        longPressed1 = buttonLongPress[0];
        longPressed2 = buttonLongPress[1];
        longPressed3 = buttonLongPress[2];

        allIdle = IsIdle(0) && IsIdle(1) && IsIdle(2);
        

        // update mode
        if (longPressed1 && longPressed2  && allIdle)
        {
            mode = MODE_DIGIT_INCREMENT_ROTATED;
            buttonLongPress[0] = 0;
            buttonLongPress[1] = 0;
            buttonLongPress[2] = 0;
        }
        else if (longPressed1 && longPressed3 && allIdle)
        {
            mode = MODE_SCROLLING_DIGITS;
            buttonLongPress[0] = 0;
            buttonLongPress[1] = 0;
            buttonLongPress[2] = 0;
        }
        else if (longPressed1 && allIdle) { mode = MODE_SINGLE_DOT_ORBIT; buttonLongPress[0] = 0; }
        else if (longPressed2 && allIdle) { mode = MODE_DIGIT_INCREMENT; buttonLongPress[1] = 0; }
        else if (longPressed3 && allIdle) { mode = MODE_DIGIT_INCREMENT_INVERTED; buttonLongPress[2] = 0; }

        // resets after mode change
        if (mode != prevMode)
        {
            prevMode = mode;
            delayCount = 0; 
            step = (mode == MODE_SCROLLING_DIGITS) ? 1 : 0;
        }
         
        // show on dot matrix
        DisplayRefresh(mode, step);
        
        delayCount++; 
        if (delayCount >= framesDelay[mode])
        {
            step++;
            delayCount = 0;
        }   
        if (step >= framesCount[mode]) { step = 0; }
    }
}


void DisplayRefresh(uint8_t mode, uint8_t step)
{
    uint8_t column;
    int8_t leftEdge;
    
    for (column = 0; column < COLS; column++)
    {    
        PORTD = 0xFF;
        PORTC = 1 << column;

        switch (mode)
        {
            case MODE_BOUNCE:
                PORTD = Mode_Bounce(step, column);
                break;
            case MODE_SINGLE_DOT_ORBIT:
                PORTD = Mode_SingleDotOrbit(step, column);
                break;
            case MODE_DIGIT_INCREMENT:
                leftEdge = 2;
                PORTD = DrawDigit(step, column, leftEdge); 
                break;
            case MODE_DIGIT_INCREMENT_INVERTED:
                leftEdge = 2;
                PORTD = ~DrawDigit(step, column, leftEdge) | 0xE0;
                break;
            case MODE_DIGIT_INCREMENT_ROTATED:
                PORTD = Mode_RotatedNumber(step, column); 
                break;
            case MODE_SCROLLING_DIGITS:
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


void Button_Update(uint8_t buttonIndex)
{
    buttonState[buttonIndex] = Button_ReadState(buttonIndex);
    // increment on hold
    if (buttonState[buttonIndex] == BUTTON_STATE_HOLD  && buttonDelayCount[buttonIndex] < LONG_PRESS_THRESHOLD)
    {
        buttonDelayCount[buttonIndex]++;
    }
    // flag long press and reset counter
    if (buttonState[buttonIndex] == BUTTON_STATE_RELEASED)
    {
        if (buttonDelayCount[buttonIndex] >= LONG_PRESS_THRESHOLD)
        {
            buttonLongPress[buttonIndex] = 1;
        }
        buttonDelayCount[buttonIndex] = 0;
    }
}


uint8_t Button_ReadState(uint8_t buttonPinIndex)
{
    // 2-bit memory for storing current state (bit 0) and previous state (bit 1)
    static uint8_t state[BUTTONS_COUNT] = {BUTTON_STATE_IDLE, BUTTON_STATE_IDLE, BUTTON_STATE_IDLE};
    state[buttonPinIndex] <<= 1;
    state[buttonPinIndex] |= !!(PINA & (1 << buttonPinIndex)) & (1 << 0);
    state[buttonPinIndex] &= 0x03;
    return state[buttonPinIndex];
}


uint8_t IsIdle(uint8_t buttonIndex)
{
    return (buttonState[buttonIndex] == BUTTON_STATE_IDLE);
}


uint8_t Mode_Bounce(uint8_t step, uint8_t column)
{
    uint8_t position;
    
    if (step < COLS)
    {
        position = 7 - step;
    }  
    else
    {
        position = step - 7;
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
        dotRow = ROWS - 1;
        dotColumn = step - 11;    
    }
    else
    {  
        dotRow = framesCount[MODE_SINGLE_DOT_ORBIT] - step;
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


uint8_t Mode_RotatedNumber(uint8_t step, uint8_t column)
{
    uint8_t portD = 0xFF;
    uint8_t leftEdge = 1;
    uint8_t origRowNumber = column - leftEdge;
    uint8_t i;
    uint8_t origBitValue;

    if (column >= leftEdge && column <= leftEdge + 4)
    {
        for (i = 0; i < DIGIT_WIDTH; i++)
        {
            origBitValue = !!(digits[step][i] & (1 << origRowNumber));
            if (origBitValue == 0)
            {
                portD &= ~(1 << (3 - i));
            }
        }
    }

    return portD;
}


uint8_t Mode_ScrollNumber(uint8_t step, uint8_t column)
{
    uint8_t digit = step / SCROLL_STEPS_PER_DIGIT;
    uint8_t result = 0xFF;
    int8_t leftEdge = 6 - (step % SCROLL_STEPS_PER_DIGIT);

    result &= DrawDigit(digit, column, leftEdge);
    result &= DrawDigit((digit + 1) % DIGITS_COUNT, column, leftEdge + SCROLL_STEPS_PER_DIGIT);

    return result;
}


uint8_t DrawDigit(uint8_t digit, uint8_t column, int8_t leftEdge)
{
    uint8_t portD = 0xFF;

    if (column >= leftEdge && column <= leftEdge + 2)
    {
        portD = digits[digit][column - leftEdge];
    }

    return portD;
}