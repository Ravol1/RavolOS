#include "io.h"



void serial_init() {
    outb(COM1 + 1, 0x00);   // disabilita interrupt
    outb(COM1 + 3, 0x80);   // abilita DLAB
    outb(COM1 + 0, 0x03);   // divisore 3 → 38400 baud
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);   // 8 bit, no parità, 1 stop
    outb(COM1 + 2, 0xC7);   // FIFO on
    outb(COM1 + 4, 0x0B);   // RTS/DSR set
}

void serial_putc(char c) {
    while (!(inb(COM1 + 5) & 0x20)) { }   // attendi THR vuoto
    outb(COM1, c);
}

void serial_write(char* str) {
    for(; *str != '\0'; ++str){
        serial_putc(*str);
    }
}


void io_init(void) {
    serial_init();
}