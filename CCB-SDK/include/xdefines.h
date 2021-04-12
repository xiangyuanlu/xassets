#ifndef X_DEFINES_H
#define X_DEFINES_H

#if !defined(_MSC_VER)
#    include <stdint.h>
#    include <stdbool.h>
#else
# error "microsoft c/c++ is not supported, use mingw64-gcc on windows or gcc on linux"
#endif

#define MAX_SYS_INFO_SIZE         24
#define HOSTNAME_BUF_SIZE         64
#define MAX_IF                    12
typedef uint32_t uint32;

#if !defined(bool)
#    define bool char
#endif

#if !defined(NULL)
#    define NULL ((void*)0)
#endif

#if !defined(INVALID)
#    define INVALID ((void*)-1)
#endif

#if !defined(true)
#    define true 1
#endif

#if !defined(false)
#    define false 0
#endif

#if !defined(TRUE)
#    define TRUE 1
#endif

#if !defined(FALSE)
#    define FALSE 0
#endif

#if !defined(MIN_BUF_SIZE)
#    define MIN_BUF_SIZE 256
#endif

#if !defined(SMALL_BUF_SIZE)
#    define SMALL_BUF_SIZE 512
#endif

#if !defined(AVG_BUF_SIZE)
#    define AVG_BUF_SIZE 2048
#endif

#if !defined(MAX_BUF_SIZE)
#    define MAX_BUF_SIZE 8192
#endif

#if defined(__STDC__)
#    define C89
#    if defined(__STDC_VERSION__)
#        define C90
#        if (__STDC_VERSION__ >= 199409L)
#            define C94
#        endif
#        if (__STDC_VERSION__ >= 199901L)
#            define C99
#        endif
#        if (__STDC_VERSION__ >= 201112L)
#            define C11
#        endif
#    endif
#endif

#if defined(WIN32) || defined(_WIN32) || defined(WIN64) ||defined(_WIN64)
#    if defined(WIN64) || defined(_WIN64)
#        define ENV64BIT
#    else
#        define ENV32BIT
#    endif
#endif

#if defined(__GNUC__)
#    if defined(__x86_64) || defined(__x86_64__) || defined(__ppc64__) || defined(__aarch64__)
#        define ENV64BIT
#    else
#        define ENV32BIT
#    endif
#endif

#endif /* X_DEFINES_H */
