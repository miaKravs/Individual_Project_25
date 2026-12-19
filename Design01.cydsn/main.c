#include "project.h"
#include <string.h>

#define TABLE_SIZE   32u
#define CMD_LEN      24u
#define TIMER_CLOCK  1000000UL
#define DEFAULT_FREQ 10u

#define SINE      0u
#define TRIANGLE  1u
#define SAW       2u

/* PWM Period = 249, Compare range = 0..249. */
static const uint16 sineTable[TABLE_SIZE] = {
    125, 149, 172, 194, 213, 228, 240, 247,
    249, 247, 240, 228, 213, 194, 172, 149,
    125, 100,  77,  55,  36,  21,   9,   2,
      0,   2,   9,  21,  36,  55,  77, 100
};

static const uint16 triangleTable[TABLE_SIZE] = {
      0,  16,  31,  47,  62,  78,  93, 109,
    125, 140, 156, 171, 187, 202, 218, 233,
    249, 233, 218, 202, 187, 171, 156, 140,
    125, 109,  93,  78,  62,  47,  31,  16
};

static const uint16 sawTable[TABLE_SIZE] = {
      0,   8,  16,  23,  31,  39,  47,  54,
     62,  70,  78,  86,  93, 101, 109, 117,
    125, 132, 140, 148, 156, 163, 171, 179,
    187, 195, 202, 210, 218, 226, 233, 241
};

static volatile uint8 waveType = SINE;
static volatile uint8 sampleIndex = 0u;
static uint16 currentFrequency = DEFAULT_FREQ;

CY_ISR(Timer_ISR)
{
    //(void)Timer_ReadStatus();
    Timer_ClearInterrupt(Timer_INTR_MASK_TC);

    if (waveType == SINE)
        PWM_WriteCompare(sineTable[sampleIndex]);
    else if (waveType == TRIANGLE)
        PWM_WriteCompare(triangleTable[sampleIndex]);
    else
        PWM_WriteCompare(sawTable[sampleIndex]);

    sampleIndex = (uint8)((sampleIndex + 1u) % TABLE_SIZE);
}

static void SelectWave(uint8 type)
{
    uint8 saved = CyEnterCriticalSection();
    waveType = type;
    sampleIndex = 0u;
    CyExitCriticalSection(saved);
}

static uint16 CalculatePeriod(uint16 frequency)
{
    uint32 rate = (uint32)TABLE_SIZE * frequency;
    return (uint16)(((TIMER_CLOCK + rate / 2u) / rate) - 1u);
}

static uint8 SetFrequency(const char *cmd)
{
    uint32 frequency = 0u;
    const char *p = cmd + 5;

    if (*p == '\0')
        return 0u;

    while (*p != '\0')
    {
        if ((*p < '0') || (*p > '9'))
            return 0u;

        frequency = frequency * 10u + (uint32)(*p - '0');
        if (frequency > 100u)
            return 0u;
        ++p;
    }

    if ((frequency < 10u) || (frequency > 100u))
        return 0u;

    Timer_WritePeriod(CalculatePeriod((uint16)frequency));
    currentFrequency = (uint16)frequency;
    return 1u;
}

static void PrintStatus(void)
{
    char digits[4];
    uint16 f = currentFrequency;
    uint8 n = 0u;

    UART_UartPutString("Wave: ");
    if (waveType == SINE)
        UART_UartPutString("SINE");
    else if (waveType == TRIANGLE)
        UART_UartPutString("TRI");
    else
        UART_UartPutString("SAW");

    if (f >= 100u)
        digits[n++] = (char)('0' + f / 100u);
    digits[n++] = (char)('0' + (f / 10u) % 10u);
    digits[n++] = (char)('0' + f % 10u);
    digits[n] = '\0';

    UART_UartPutString(", requested frequency: ");
    UART_UartPutString(digits);
    UART_UartPutString(" Hz\r\n");
}

static void ProcessCommand(const char *cmd)
{
    if (strcmp(cmd, "SINE") == 0)
    {
        SelectWave(SINE);
        UART_UartPutString("Sine selected\r\n");
    }
    else if (strcmp(cmd, "TRI") == 0)
    {
        SelectWave(TRIANGLE);
        UART_UartPutString("Triangle selected\r\n");
    }
    else if (strcmp(cmd, "SAW") == 0)
    {
        SelectWave(SAW);
        UART_UartPutString("Saw selected\r\n");
    }
    else if (strncmp(cmd, "FREQ ", 5u) == 0)
    {
        if (SetFrequency(cmd))
            PrintStatus();
        else
            UART_UartPutString("Incorrect frequency (10..100 Hz)\r\n");
    }
    else if (strcmp(cmd, "STATUS") == 0)
    {
        PrintStatus();
    }
    else if (strcmp(cmd, "HELP") == 0)
    {
        UART_UartPutString("SINE - sine wave\r\n"
                           "TRI - triangle wave\r\n"
                           "SAW - saw wave\r\n"
                           "FREQ 10..100 - set frequency\r\n"
                           "STATUS - show current settings\r\n"
                           "HELP - show commands\r\n");
    }
    else
    {
        UART_UartPutString("Incorrect command\r\n");
    }
}

int main(void)
{
    char command[CMD_LEN];
    uint8 ch;
    uint8 pos = 0u;
    uint8 overflow = 0u;

    UART_Start();
    PWM_Start();
    PWM_WriteCompare(sineTable[0]);

    isr_Timer_StartEx(Timer_ISR);
    Timer_Start(); /* TopDesign Period = 3124, initial frequency = 10 Hz. */
    CyGlobalIntEnable;

    UART_UartPutString("Generator ready. Type HELP.\r\n");
    PrintStatus();

    for (;;)
    {
        if (UART_SpiUartGetRxBufferSize() != 0u)
        {
            ch = UART_UartGetChar();
            if (ch == 0u)
                continue;

            if ((ch == '\r') || (ch == '\n'))
            {
                if (overflow)
                    UART_UartPutString("Command too long\r\n");
                else if (pos != 0u)
                {
                    command[pos] = '\0';
                    ProcessCommand(command);
                }
                pos = 0u;
                overflow = 0u;
            }
            else if (!overflow)
            {
                if ((ch == 8u) || (ch == 127u))
                {
                    if (pos != 0u)
                        --pos;
                }
                else if (pos < CMD_LEN - 1u)
                {
                    command[pos++] = (char)ch;
                }
                else
                {
                    overflow = 1u;
                }
            }
        }
    }
}
