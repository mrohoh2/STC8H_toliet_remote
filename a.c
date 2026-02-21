#include "stc8h.h"
#include "intrins.h"

// Define pins for two buttons
sbit KEY_OPEN  = P3^2;  // Button 1: Open Seat (Mapped to INT0, Pin 13)
sbit KEY_FLUSH = P3^3;  // Button 2: Flush (Mapped to INT1, Pin 14)

// --- Data Array 1: Open Seat ---
unsigned int code ir_data_open[75] = {
    650, 650, 650, 700, 600, 700, 650, 650, 
    4000, 1350,                             
    650, 750, 650, 700, 650, 750, 650, 750, 
    650, 700, 650, 750, 650, 700, 650, 700, 
    650, 750, 600, 750, 650, 750, 600, 750, 
    1300, 1350, 1300, 1350,                  
    650, 750, 
    1250, 1350, 
    650, 750, 650, 700, 650, 750, 650, 700, 
    650, 750, 650, 750, 600, 750, 650, 700, 
    1300, 1350, 1300, 1350, 
    650, 750, 
    1250, 1400, 
    650, 700, 650, 750, 650, 700, 650, 650, 
    650                                     
};

// --- Data Array 2: Flush (Extracted from 3rd raw data) ---
unsigned int code ir_data_flush[75] = {
    650, 650, 650, 700, 600, 700, 650, 650,
    4000, 1350,
    650, 750, 650, 700, 650, 750, 650, 750,
    650, 700, 650, 750, 650, 700, 650, 700,
    650, 750, 600, 750, 600, 800, 600, 800,
    1250, 1350,
    650, 750,
    1250, 1400, 1250, 1400,
    600, 750, 650, 700, 650, 750, 650, 700,
    650, 750, 650, 750, 600, 750, 650, 700,
    1300, 1350,
    650, 750,
    1250, 1400, 1250, 1400,
    650, 700, 650, 750, 650, 700, 650, 650,
    650
};

// Accurate microsecond delay (@24.000MHz)
void Delay_us(unsigned int us) {
    unsigned char i;
    while(us--) {
        _nop_();
        _nop_();
        i = 4;
        while (--i);
    }
}

// Millisecond delay for debounce
void Delay_ms(unsigned int ms) {
    while(ms--) Delay_us(1000);
}

// Initialize 38kHz Hardware PWM
void PWM_Init() {
    P_SW2 |= 0x80;         
    P1M1 &= ~0x02;
    P1M0 |=  0x02;

    PWMA_PS = 0x00;        
    PWMA_CCER1 = 0x00;     
    PWMA_CCMR1 = 0x68;     
    PWMA_CCER1 = 0x04;     
    
    PWMA_ARRH = (unsigned char)(631 >> 8);
    PWMA_ARRL = (unsigned char)631;
    PWMA_CCR1H = (unsigned char)(210 >> 8);
    PWMA_CCR1L = (unsigned char)210;
    
    PWMA_ENO = 0x02;       
    PWMA_BKR = 0x00;       
    PWMA_CR1 |= 0x01;      
}

// Universal IR Sender Function (Accepts array pointer and length)
void Send_IR_Raw(unsigned int code *ir_data, unsigned int len) {
    unsigned int i;
    for (i = 0; i < len; i++) {
        if (i % 2 == 0) {
            PWMA_BKR = 0x80;  // Turn ON 38kHz Carrier
            Delay_us(ir_data[i]);
        } else {
            PWMA_BKR = 0x00;  // Turn OFF Carrier
            Delay_us(ir_data[i]);
        }
    }
    PWMA_BKR = 0x00; // Final safety lock
}

void main() {
    EA = 0; 
    
    // Configure BOTH P3.2 and P3.3 as pull-up inputs (0x0C = 0000 1100 in binary)
    P3M1 &= ~0x0C; 
    P3M0 &= ~0x0C;

    PWM_Init(); 

    // Enable External Interrupt 0 (Open Button)
    IT0 = 1; 
    EX0 = 1; 

    // Enable External Interrupt 1 (Flush Button)
    IT1 = 1; 
    EX1 = 1; 

    EA = 1;  // Enable global interrupts

    while(1) {
        // --- Action 1: Open Button Pressed ---
        if (KEY_OPEN == 0) {
            EX0 = 0; EX1 = 0; // Disable both interrupts during action
            Delay_ms(20); 
            if (KEY_OPEN == 0) {
                Send_IR_Raw(ir_data_open, 75); // Send OPEN array
                while(KEY_OPEN == 0); 
                Delay_ms(20); 
            }
            IE0 = 0; IE1 = 0; // Clear flags
            EX0 = 1; EX1 = 1; // Re-enable interrupts
        }
        
        // --- Action 2: Flush Button Pressed ---
        if (KEY_FLUSH == 0) {
            EX0 = 0; EX1 = 0; 
            Delay_ms(20); 
            if (KEY_FLUSH == 0) {
                Send_IR_Raw(ir_data_flush, 75); // Send FLUSH array
                while(KEY_FLUSH == 0); 
                Delay_ms(20); 
            }
            IE0 = 0; IE1 = 0; 
            EX0 = 1; EX1 = 1; 
        }
        
        // Sleep Mode (MCU wakes up if EITHER INT0 or INT1 is triggered)
        PCON = 0x02; 
        
        _nop_();
        _nop_();
    }
}

// ISR for INT0 (Open Button Wake-up)
void INT0_Isr() interrupt 0 {}

// ISR for INT1 (Flush Button Wake-up)
void INT1_Isr() interrupt 2 {}