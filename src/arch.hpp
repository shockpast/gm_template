#pragma once

#if defined( linux ) or defined( __linux__ )
    #define ARCH_LINUX 1
    #define ARCH_WINDOWS 0
#else
    #define ARCH_LINUX 0
    #define ARCH_WINDOWS 1
#endif

#if defined( __i386__ )
    #define ARCH_X86 1
    #define ARCH_X64 0
#else
    #define ARCH_X86 0
    #define ARCH_X64 1
#endif

#if defined(_WIN32)
    #define EXPORT extern "C" __declspec( dllexport )
#else
    #define EXPORT extern "C" __attribute__( ( visibility( "default" ) ) )
#endif

#if ARCH_LINUX
    #include <dlfcn.h>
    #include <link.h>
#else
    #define WIN32_LEAN_AND_MEAN
    #include <Windows.h>
#endif
