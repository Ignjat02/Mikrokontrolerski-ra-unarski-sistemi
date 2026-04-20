/**
 * @file main.c
 * @brief Demo Timer multiplex
 *
 * In this example number 12 is displayed on multiplexed 7 segment LED display
 *
 * @date 2021
 * @author  Marija Bezulj [meja@etf.bg.ac.rs]
 *
 * @version [1.0 - 04/2021] Initial version
 */

#include <msp430.h>
#include <stdint.h>
#include <stdlib.h>
#include "function.h"

#define TIMER_PERIOD        (16)  /* ~5ms (4.97ms)  */
#define CONV_PERIOD  (4096)
#define DEBOUNCE_PERIOD (160)  /* ~50ms */

/**
 * @brief Number to be displayed
 */
static int  NUMBER = 0;

int* number_list = NULL;  // Pointer to dynamically allocated array
int  list_size = 0;       // Current size of the list

/**
 * @brief array of digits used for display
 */
static volatile uint8_t digits[2] = {0};

/**
 * @brief Function that populates digit array
 * @author Strahinja Jankovic
 */
void display(const uint16_t number)
{
    uint16_t nr = number;
    uint8_t tmp;
    uint16_t converted = 0;
    for (tmp = 8; tmp > 0; tmp--) {
        converted = __bcd_add_short(converted, converted);
        if ((nr & BIT7) != 0) {
            converted = __bcd_add_short(converted, 1);
        }
        nr <<= 1;
    }
    for (tmp = 0; tmp < 2; tmp++)
    {
        digits[tmp] = (converted & (0xf << tmp*4)) >> tmp*4;
    }
}

void list_maker(int number)
{
    int* temp_list = realloc(number_list, (list_size + 1) * sizeof(int));
    if (temp_list != NULL) {
        number_list = temp_list;
        number_list[list_size] = number;
        list_size += 1;
    }
}

/**
 * @brief Main function
 * Initialize the 7seg display and timer in compare mode.
 * ISR will multiplex the display
 */
int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;   // stop watchdog timer
    // sevenseg 1
    P7DIR |= BIT0;              // set P7.0 as out (SEL1)
    P7OUT |= BIT0;              // disable display 1
    // sevenseg 2
    P6DIR |= BIT4;              // set P6.4 as out (SEL2)
    P6OUT |= BIT4;              // disable display 2

    // a,b,c,d,e,f,g
    P2DIR |= BIT6 | BIT3;              // configure P2.3 and P2.6 as out
    P3DIR |= BIT7;                     // configure P3.7 as out
    P4DIR |= BIT3 | BIT0;              // configure P4.0 and P4.3 as out
    P8DIR |= BIT2 | BIT1;              // configure P8.1 and P8.2 as out

    // init TA0 as compare in up mode
    TA0CCR0 = TIMER_PERIOD;     // set timer period in CCR0 register
    TA0CCTL0 = CCIE;            // enable interrupt for TA10CCR0
    TA0CTL = TASSEL__ACLK | MC__UP; //clock select and up mode

    // TAJMER TB0
    TB0CCTL0 |= CCIE;           // enable c/c interrupt
    TB0CCR0 = CONV_PERIOD;     // set timer period for compare mode
    TB0CTL = TASSEL__ACLK | ID__8 ; //clock time

    // configure button S1
    P1REN |= BIT1;              // enable pull up/down
    P1OUT |= BIT1;              // set pull up
    P1DIR &= ~BIT1;             // configure P1.4 as in
    P1IES |= BIT1;              // interrupt on falling edge
    P1IFG &= ~BIT1;             // clear flag
    P1IE  |= BIT1;              // enable interrupt

    // configure button S1
    P1REN |= BIT4;              // enable pull up/down
    P1OUT |= BIT4;              // set pull up
    P1DIR &= ~BIT4;             // configure P1.4 as in
    P1IES |= BIT4;              // interrupt on falling edge
    P1IFG &= ~BIT4;             // clear flag
    P1IE  |= BIT4;              // enable interrupt

    // S2 (switch 2) init
    P1REN |= BIT5;              // enable pull up/down
    P1OUT |= BIT5;              // set pull up
    P1DIR &= ~BIT5;             // configure P1.5 as in
    P1IES |= BIT5;              // interrupt on falling edge
    P1IFG &= ~BIT5;             // clear flag
    P1IE  |= BIT5;              // enable interrupt

    // S2 (switch 2) init
    P2REN |= BIT1;              // enable pull up/down
    P2OUT |= BIT1;              // set pull up
    P2DIR &= ~BIT1;             // configure P1.5 as in
    P2IES |= BIT1;              // interrupt on falling edge
    P2IFG &= ~BIT1;             // clear flag
    P2IE  |= BIT1;              // enable interrupt

    __enable_interrupt();

    while(1);
}


void __attribute__ ((interrupt(TIMER0_A0_VECTOR))) CCR0ISR (void)
{
    static uint8_t current_digit = 0;


    if (current_digit == 1)
    {
        P6OUT |= BIT4;          // turn off SEL2
        // DAT AIN'T OPTIMAL:
        WriteLed(digits[current_digit]);    // define seg a..g
        P7OUT &= ~BIT0;         // turn on SEL1
    }
    else if (current_digit == 0)
    {
        P7OUT |= BIT0;
        // DAT AIN'T OPTIMAL:
        WriteLed(digits[current_digit]);
        P6OUT &= ~BIT4;
    }
    current_digit = (current_digit + 1) & 0x01;

    return;
}

void __attribute__ ((interrupt(PORT1_VECTOR))) P1ISR (void)
{
    if ((P1IFG & BIT4) != 0)        // check if P1.4 flag is set
    {
        if ((P1IN & BIT4) == 0)     // check if P1.4 is pressed
        {
            __delay_cycles(DEBOUNCE_PERIOD);  // debounce delay
            if ((P1IN & BIT4) == 0) {
                if (TB0CTL & MC__UP)
                {
                     TB0CTL &= ~MC__UP;  // stop timer
                }
                else
                {
                     TB0CTL |= MC__UP;  // start timer
                }
            }
        }

        P1IFG &= ~BIT4;             // clear P1.4 flag
    }

    if ((P1IFG & BIT5) != 0)        // check if P1.5 flag is set
    {
        if ((P1IN & BIT5) == 0)     // check if P1.5 is pressed
        {
            __delay_cycles(DEBOUNCE_PERIOD);  // debounce delay
            if ((P1IN & BIT5) == 0) {
                TB0CTL &= ~MC__UP;
                NUMBER = 0;
                display(NUMBER);
                free(number_list);
                number_list = NULL;
                list_size = 0;
            }
        }

        P1IFG &= ~BIT5;             // clear P1.5 flag
    }

    if ((P1IFG & BIT1) != 0)        // check if P1.1 flag is set
    {
        if ((P1IN & BIT1) == 0)     // check if P1.1 is pressed
        {
            __delay_cycles(DEBOUNCE_PERIOD); // debounce delay
            if ((P1IN & BIT1) == 0) {
                list_maker(NUMBER);
            }
        }

        P1IFG &= ~BIT1;             // clear P1.1 flag
    }
}

void __attribute__ ((interrupt(TIMER0_B0_VECTOR))) TB0_ISR (void)
{
    // Clear the interrupt flag
    if (NUMBER > 58) {
        NUMBER = 0;
        free(number_list);
        number_list = NULL;
        list_size = 0;
    } else {
        NUMBER += 1;
    }
    display(NUMBER);
    TB0CCTL0 &= ~CCIFG;
}

void __attribute__ ((interrupt(PORT2_VECTOR))) P2ISR (void)
{
    if ((P2IFG & BIT1) != 0)        // check if P2.1 flag is set
    {
        if ((P2IN & BIT1) == 0)     // check if P2.1 is pressed
        {
            __delay_cycles(DEBOUNCE_PERIOD);  // debounce delay

            // Check again to make sure the button is still pressed
            if ((P2IN & BIT1) == 0) {
                TB0CTL &= ~MC__UP;

                static int i = 0; // Use a static local variable for index

                if (number_list) {
                    if (i >= list_size) {
                        i = 0;  // Reset index to 0 if it reaches the end
                    }
                    display(number_list[i]);
                    i++;
                }
            }
        }

        P2IFG &= ~BIT1;             // clear P2.1 flag
    }
}

