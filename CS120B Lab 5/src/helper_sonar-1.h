#include <avr/io.h>
#include <avr/interrupt.h>
//#include <avr/signal.h>
#include <util/delay.h>

#ifndef HELPER_H
#define HELPER_H

//Functionality - finds the greatest common divisor of two values
//Parameter: Two long int's to find their GCD
//Returns: GCD else 0
unsigned long int findGCD(unsigned long int a, unsigned long int b)
{
	unsigned long int c;
	while(1){
		c = a % b;
		if( c == 0 ) { return b; }
		a = b;
		b = c;
	}
	return 0;
}

unsigned char SetBit(unsigned char x, unsigned char k, unsigned char b) {
   return (b ?  (x | (0x01 << k))  :  (x & ~(0x01 << k)) );
              //   Set bit to 1           Set bit to 0
}

unsigned char GetBit(unsigned char x, unsigned char k) {
   return ((x & (0x01 << k)) != 0);
}

 
// int nums[16] = {0b1111110, 0b0110000, 0b1101101, 0b1111001, 0b0110011, 0b1011011, 0b1011111, 0b1110000, 0b1111111, 0b1111011, 0b1110111, 0b0011111, 0b1001110, 0b0111101, 0b1001111, 0b1000111 }; 
// // a  b  c  d  e  f  g
int nums[20] = {
    0b1111110, // 0
    0b0110000, // 1
    0b1101101, // 2
    0b1111001, // 3
    0b0110011, // 4
    0b1011011, // 5
    0b1011111, // 6
    0b1110000, // 7
    0b1111111, // 8
    0b1111011, // 9
    0b1110111, // 10 A
    0b0011111, // 11 b
    0b1001110, // 12 C
    0b0111101, // 13 d
    0b1001111, // 14 E
    0b1000111, // 15 F
    0b0000001, // 16 - blank
    0b0111110, // 17 U
    0b0001110, // 18 L
    0b0000101, // 19 r
};

// void outNum(int num){
// 	PORTD = nums[num] << 1;
//   	PORTB = SetBit(PORTB, 1 ,nums[num]&0x01);
// }
void outNum(int num){
    int n = nums[num];
    PORTD = (PORTD & 0x03);
    PORTD |= ((n >> 6) & 0x01) << 2; // bit6 (A) → PD2
    PORTD |= ((n >> 5) & 0x01) << 3; // bit5 (B) → PD3
    PORTD |= ((n >> 4) & 0x01) << 4; // bit4 (C) → PD4
    PORTD |= ((n >> 3) & 0x01) << 5; // bit3 (D) → PD5
    PORTD |= ((n >> 2) & 0x01) << 6; // bit2 (E) → PD6
    PORTD |= ((n >> 1) & 0x01) << 7; // bit1 (F) → PD7
    PORTC = (PORTC & 0xFB) | ((n & 0x01) << 2); // bit0 (G) → PC2
}

#endif /* HEPLER_H */