/* header file for my_printf.c
 written by Peter Miller 15-10-2025
 Aims to provide "bug free" printf/sprintf/snprintf/fprintf functions even with UCRT library which has known bugs
*/
/*----------------------------------------------------------------------------
 * MIT License:
 *
 * Copyright (c) 2025,2026 Peter Miller
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHOR OR COPYRIGHT HOLDER BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *--------------------------------------------------------------------------*/
 
 /* for attribute definitions see e.g. https://stackoverflow.com/questions/11621043/how-should-i-properly-use-attribute-format-printf-x-y-inside-a-class 
    and https://gcc.gnu.org/onlinedocs/gcc/Common-Function-Attributes.html#Common-Function-Attributes
 */
#ifndef _my_printf_h
#define _my_printf_h
 #ifdef __cplusplus
 extern "C" {
 #endif 
	int my_sprintf(char *outs, const char *zfmt,...)
	#if (defined(__GNUC__) || defined(__clang__)) && !defined(__BORLANDC__)
		__attribute__ ((format (gnu_printf, 2, 3)))
	#endif
		;
	int my_snprintf(char *outs, size_t num,const char *zfmt,...)
	#if (defined(__GNUC__) || defined(__clang__)) && !defined(__BORLANDC__)
		__attribute__ ((format (gnu_printf, 3, 4))) 
	#endif
		;
	int my_printf(const char *zfmt,...)
	#if (defined(__GNUC__) || defined(__clang__)) && !defined(__BORLANDC__)
		__attribute__ ((format (gnu_printf, 1, 2))) 
	#endif
		;
	int my_fprintf(FILE *fo,const char *zfmt,...)
	#if (defined(__GNUC__) || defined(__clang__)) && !defined(__BORLANDC__)
		__attribute__ ((format (gnu_printf, 2, 3)))
	#endif
		;
 #ifdef __cplusplus
    }
 #endif	
#endif /* _my_printf_h */