/* my_printf.c

 Written by Peter Miller 15-10-2025
 
 provides versions of printf,sprintf and snprintf that examine the format string and either use the UCRT library or the mingw library version
 It uses UCRT unless format string could invoke a known bug.
   %#.0f prints incorrectly (e.g. "n.an") [reported to Microsoft in 2023 see https://developercommunity.visualstudio.com/t/UCRTs-formatting-functions-may-incorrec/10519861 ]
   I found similar bugs in %#.0F , %#.0e , %#.0E, %#.0a and %#.0A which are all trapped.
     
 If running under windows and gcc with the MSVCRT (and not the UCRT) then always uses the mingw runtimes (as if __USE_MINGW_ANSI_STDIO was set to 1), as the printf in the MSVCRT predates C99 (and also has some bugs).
 If not running with UCRT or mingw then just adds some format string sanity checks and calls library "printf", but potentially could provide other workarounds.

Provides the following functions:
 int my_sprintf(char *outs, const char *zfmt,...) ;
 int my_snprintf(char *outs, size_t num,const char *zfmt,...);
 int my_printf(const char *zfmt,...);
 int my_fprintf(FILE *fo,const char *zfmt,...);
 
 Here, check_printf() checks against the base ISO C17 standard (which is what ya_printf is based on), or if EFORMAT is defined checks the complete syntax accepted by ya_printf()
 18-11-2025 - expanded to allow %w (from C23) - means need to copy format string as we "patch" this to %I
 
*/
/*----------------------------------------------------------------------------
 * MIT License:
 *
 * Copyright (c) 2025 Peter Miller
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
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <float.h>
#include <math.h>
//#include "nan_type.h"
#include <inttypes.h>
#include <ctype.h>
#include <stdarg.h>

#define DEBUGF /* print warnings about invalid format strings */
#define EFORMAT /* extended format, basically matching ya_printf() , otherwise stricks to ISO C99/C17 */

static bool check_printf(char *fmt)
{
 // select sprintf or __mingw_sprintf() - based om format-string "fmt", using sprintf whenever possible, returning true means should use mingw version
 // this does not do a complete analysis of the format string , but it should parse correctly all valid format strings  	
 bool use_ming=false; // only used when mingw is possible

 // scan format specification and decide if possible with sprintf
#ifdef EFORMAT
 const char *allowed_spec = "diuoxXfFeEgGaAcsnpbBCS"; // added b,B (binary) and C,S (wide char and wide char string)
#else 
 const char *allowed_spec = "diuoxXfFeEgGaAcsnp"; // %% is special case within the code below - this list matches C99/C17.
#endif 
 char *p = fmt;
 int err=0; // set if an error found in the format specification
 if(fmt==NULL) return false;
 while (*p) 
   {
    if (*p != '%') { p++;  continue; } // skip characters till we have a %
#if defined(_UCRT) 
	const char *startf=p;// % found so we have the start of a new format specifier 
#endif	
    p++; // skip over the leading %
    if (*p == '%') { p++;  continue; } /* literal "%%" */
	// start of a new format specification (we have already skipped the initial %
    /* 1) flags: -, +, space, #, 0 - this list matches C17 . Allowed in any order and multiple flags are also OK */
#ifdef EFORMAT
	while (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0' || *p == '\''|| *p == '$') { p++; } /* added ' for grouping in 1000,s - POSIX, $ adds SI multiplier  */
#else    
    while (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0') { p++; }
#endif
    /* 2) width: optional "*" or "digits"   */
    if (*p == '*') 
		{ p++; 
    	} 
	 else 
		{
         while (isdigit(*p)) { p++;  }
    	}	

    /* 3) precision: optional ".*" or ".digits"  */
    if (*p == '.') 
		{
         p++; 
        if (*p == '*') 
			{
             p++; 
            }
         else 
		 	{
             if (!isdigit((unsigned char)*p)) 
				{
#ifdef DEBUGF				
                 fprintf(stderr,"check_printf(%s): At position %zd (%c): Precision requires digits or '*' after .",fmt,(p-fmt),*p);
#endif                 
                 err= 3;
                 continue;
            	}
             while (isdigit((unsigned char)*p)) { p++;  }
        	}
    	}	

    /* 4) length modifiers: hh, h, ll, l, j, z, t, L */
    if (*p == 'h') 
		{
         p++; 
         if (*p == 'h') { p++;  } /* hh */
        }
     else if (*p == 'l') 
	 	{
         p++; 
         if (*p == 'l') { p++;  } /* ll */
        }
     else if (*p == 'j' || *p == 'z' || *p == 't' || *p == 'L') 
	 	{
#if defined(__GNUC__) && defined(_WIN32) && !(defined(__BORLANDC__)) //  gcc has a different format for long doubles than Windows. Windows treats LD as the same as double, whereas gcc on windows32 makes long double a float80 (12 bytes), on windows64 gcc used a float80 as 16 bytes
	 	 if(*p == 'L') use_ming=true; // both _UCRT & MSCCRT  versions on Windows (32 & 64 bit) treat long doubles the same way (as being the same as doubles)
#endif	 	 
         p++; 
    	}
#ifdef EFORMAT
	else if(*p=='Q') p++;
	else if(*p=='I' || *p=='w')
		{/* either I, I32, I64 or I128 - just check I {optional digits } - for C23 "w" is added which behaves in the same way  */    
		 if(*p=='w') *p='I'; // %w not supported by others - so change %w to %I which is supported	
		 p++;
		 while (isdigit((unsigned char)*p)) { p++;  }
		}
#endif
    /* 5) conversion specifier */
    if (*p == '\0') // unexpected end of string - should be a conversion specifier
		{
         // err_out(start - format, "Stray '%' at end of format string", ud);
#ifdef DEBUGF         
         fprintf(stderr,"check_printf(%s): At position %zd (%c): unexpected end of string - should be a conversion specifier",fmt,(p-fmt),*p);
#endif         
         err= 4;
         continue; // *p=0 so must not do p++
        }
    
    char conv = *p;
    /* Check for conversion specifier */
    if (strchr(allowed_spec, conv) == NULL) 
		{
#ifdef DEBUGF		 
		 fprintf(stderr,"check_printf(%s): At position %zd (%c): Unknown or disallowed conversion specifier '%c'",fmt,(p-fmt),*p,conv);
#endif		 
         err= 5;
         p++; // skip invalid conversion specifier
         continue;
    	}
    p++; 
    // now have whole format specifier from startf and length p-startf
#ifdef _UCRT /* these bugs are found on both w32 and w64 and are in the UCRT [nothing to do with gcc] */
	if(strncmp(startf,"%#.0f",p-startf)==0) use_ming=true; // _UCRT version does not support "%#.0f" correctly see https://developercommunity.visualstudio.com/t/UCRTs-formatting-functions-may-incorrec/10519861
	else if(strncmp(startf,"%#.0F",p-startf)==0) use_ming=true; // other similar issues identified by test code below
	else if(strncmp(startf,"%#.0e",p-startf)==0) use_ming=true; 
	else if(strncmp(startf,"%#.0E",p-startf)==0) use_ming=true; // %g is OK
	else if(strncmp(startf,"%#.0a",p-startf)==0) use_ming=true;
	else if(strncmp(startf,"%#.0A",p-startf)==0) use_ming=true;
#endif    
   } // end of while (*p)
 // have processed all of format string - can now make the final decision
 if(err) use_ming=true; // ming version is used by default if an err is found in format string (as that's what I used to use as a baseline)

 return use_ming;
}

static char fmt[4096]; /* big buffer for format - allows us to edit it to fix issues */

int my_sprintf(char *outs, const char *zfmt,...)
{va_list arglist;
 // select sprintf or __mingw_sprintf() - based om format, using sprintf whenever possible
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-but-set-variable" 	    	
 bool use_ming=false; // only used when mingw is possible
#pragma GCC diagnostic pop
 int r=0; // return value
 *fmt=0;// zero string , then concatinate to it as strncpy can leave the string not null terminated!
 strncat(fmt,zfmt,sizeof(fmt)-1); // creat a copy so check_printf() can change it if necessary to fix things 
 use_ming=check_printf(fmt); // check all of format string.
 
#if ( (defined(__USE_MINGW_ANSI_STDIO ) && __USE_MINGW_ANSI_STDIO==1 ) || (defined(__GNUC__) && defined(_WIN32) && defined(__MSVCRT__) && !defined(_UCRT)) ) && !defined(__BORLANDC__)
 use_ming=true; // if using the MSVCRT under gcc always use the mingw library functions
#endif
#if 0  
 if(use_ming) printf("Using mingw version of sprintf\n");
 else printf("Using local version of sprintf\n");
#endif  
 // now call required routine 
 va_start(arglist, zfmt);
#if defined( __MINGW32__) && !defined(__BORLANDC__)
 if(use_ming)
 	r=__mingw_vsprintf(outs,fmt,arglist);
  else
 	r=vsprintf(outs,fmt,arglist);
#else
 r=vsprintf(outs,fmt,arglist);
#endif
 va_end(arglist);
 return r;
}
	
int my_snprintf(char *outs, size_t num,const char *zfmt,...)
{va_list arglist;
 // select sprintf or __mingw_sprintf() - based om format, using sprintf whenever possible
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-but-set-variable" 	    	
 bool use_ming=false; // only used when mingw is possible
#pragma GCC diagnostic pop
 int r=0; // return value
 *fmt=0;// zero string , then concatinate to it as strncpy can leave the string not null terminated!
 strncat(fmt,zfmt,sizeof(fmt)-1); // creat a copy so check_printf() can change it if necessary to fix things 
 use_ming=check_printf(fmt); // check all of format string. 

 
#if (defined(__USE_MINGW_ANSI_STDIO ) && __USE_MINGW_ANSI_STDIO==1 ) || (defined(__GNUC__) && defined(_WIN32) && defined(__MSVCRT__) && !defined(_UCRT))
 use_ming=true; // if using the MSVCRT under gcc always use the mingw library functions
#endif
 
#if 0  
 if(use_ming) printf("Using mingw version of snprintf\n");
 else printf("Using local version of snprintf\n");
#endif  
 // now call required routine 
 va_start(arglist, zfmt);
#ifdef __MINGW32__  
 if(use_ming)
 	r=__mingw_vsnprintf(outs,num,fmt,arglist);
  else
 	r=vsnprintf(outs,num,fmt,arglist);
#else
 r=vsnprintf(outs,num,fmt,arglist);
#endif
 va_end(arglist);
 return r;
}

int my_printf(const char *zfmt,...)
{va_list arglist;
 // select printf or __mingw_printf() - based on format, using printf whenever possible
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-but-set-variable" 	    	
 bool use_ming=false; // only used when mingw is possible
#pragma GCC diagnostic pop
 int r=0; // return value
 *fmt=0;// zero string , then concatinate to it as strncpy can leave the string not null terminated!
 strncat(fmt,zfmt,sizeof(fmt)-1); // creat a copy so check_printf() can change it if necessary to fix things 
 use_ming=check_printf(fmt); // check all of format string. 
 
#if (defined(__USE_MINGW_ANSI_STDIO ) && __USE_MINGW_ANSI_STDIO==1 ) || (defined(__GNUC__) && defined(_WIN32) && defined(__MSVCRT__) && !defined(_UCRT))
 use_ming=true; // if using the MSVCRT under gcc always use the mingw library functions
#endif
 
#if 0 
 if(use_ming) printf(stderr,"M:");
 else printf("L:");
#endif 
 // now call required routine 
 va_start(arglist, zfmt);
#if defined( __MINGW32__) && !defined(__BORLANDC__)
 if(use_ming)
 	r=__mingw_vprintf(fmt,arglist);
  else
 	r=vprintf(fmt,arglist);
#else
 r=vprintf(fmt,arglist);	
#endif
 va_end(arglist);
 return r;
}
	
int my_fprintf(FILE *fo,const char *zfmt,...)
{va_list arglist;
 // select printf or __mingw_printf() - based on format, using printf whenever possible
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-but-set-variable" 	    	
 bool use_ming=false; // only used when mingw is possible
#pragma GCC diagnostic pop
 int r=0; // return value
 *fmt=0;// zero string , then concatinate to it as strncpy can leave the string not null terminated!
 strncat(fmt,zfmt,sizeof(fmt)-1); // creat a copy so check_printf() can change it if necessary to fix things 
 use_ming=check_printf(fmt); // check all of format string. 
 
#if (defined(__USE_MINGW_ANSI_STDIO ) && __USE_MINGW_ANSI_STDIO==1 ) || (defined(__GNUC__) && defined(_WIN32) && defined(__MSVCRT__) && !defined(_UCRT))
 use_ming=true; // if using the MSVCRT under gcc always use the mingw library functions
#endif
 
#if 0 
 if(use_ming) printf(stderr,"M:");
 else printf("L:");
#endif 
 // now call required routine 
 va_start(arglist, zfmt);
#if defined( __MINGW32__) && !defined(__BORLANDC__)
 if(use_ming)
 	r=__mingw_vfprintf(fo,fmt,arglist);
  else
 	r=vfprintf(fo,fmt,arglist);
#else
 r=vfprintf(fo,fmt,arglist);	
#endif
 va_end(arglist);
 return r;
}