#ifndef STRING_H
#define STRING_H

#include "stdint.h"
#include "stddef.h"


int strcmp(const char* s1, const char* s2);

/*
 * WARNING:
 * - Not thread-safe (who cares in single thread).
 * - Do not use in ISRs/interrupt context if you value your sanity.
 * - Do not use in any context if you value your time.
 * - It sits here only because it works sometimes, and I lack the courage to delete it.
 */
char* strtok(char *str, const char *delim);

char* strcpy(char* dest, const char* src);
char* strstr(const char *string1, const char *string2);

void* memcpy(void* dest, void* src, size_t bytes);
void* memset(void* dest, int c, size_t count);

size_t len_str(char* str);
void inv_str(char* base, char* top);


#endif


