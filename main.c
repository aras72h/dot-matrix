#include <stdint.h>
#include <delay.h>
#include <io.h>

#define HALF_SECOND 32 // full frame takes 16ms * 32 = 512ms
#define COLS 8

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
uint8_t GetColumnByte(uint8_t mode, uint8_t step, uint8_t col);
void Init(void);
void main(void)
{
    uint8_t delayCount = 0;
    uint8_t step = 0;
    uint8_t mode = 6;
    uint8_t prevMode = mode;
    uint8_t firstRun = 1;
    
    Init();  
    
    if (mode == 6)
    {
        step = 2;
    }
    
    while(1)
    {  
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
        
        PORTD = GetColumnByte(mode, step, column);       
        
        delay_ms(2); 
    } 
}

uint8_t GetColumnByte(uint8_t mode, uint8_t step, uint8_t col)
{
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
        
        if (position == col)
        {
            return 0xE0;
        }
        else
        {
            return 0xFF;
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
        
        if (dotColumn == col)
        {
            return ~(1 << dotRow);
        }
        else
        {
            return 0xFF;    
        }
    }
    if (mode == 3)
    {
        return numbers[step][col];    
    }
    if (mode == 4)
    {  
        return ~numbers[step][col] | 0xE0;    
    }
    if (mode == 5)
    {
        return rotated_numbers[step][col];   
    }
    if (mode == 6)
    {   
        int8_t digit = step / 9;
        int8_t offset = step % 9;
        int8_t newCol = col + (5 - offset);

        uint8_t result = 0xFF;

        if (offset == 0 && digit > 0)
        {
            int8_t prevDigit = digit - 1;
            int8_t prevCol = col - 4;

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
    
    return 0xFF;
}

void Init(void)
{
    uint8_t step, col, bitPosition;
    
    DDRC = 0xFF;
    DDRD = 0xFF;
    PORTC = 0;
    PORTD = 0xFF;
    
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