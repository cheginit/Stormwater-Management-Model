/*
 ******************************************************************************
 Project:      OWA SWMM
 Module:       fill_malloc.c
 Description:  fills new heap blocks with 0xFF (a NaN as a double) on request,
               so a test can show the engine reading memory it never set
 ******************************************************************************
*/

#include <stddef.h>
#include <string.h>

int fill_malloc_on = 0;

// The executable's malloc replaces libc's for every library only under glibc;
// a sanitizer build keeps its own allocator.
#if defined(__has_feature)
#  if __has_feature(address_sanitizer) || __has_feature(memory_sanitizer)
#    define FILL_MALLOC_SANITIZED
#  endif
#endif
#if defined(__SANITIZE_ADDRESS__)
#  define FILL_MALLOC_SANITIZED
#endif

#if defined(__GLIBC__) && !defined(FILL_MALLOC_SANITIZED)
extern void *__libc_malloc(size_t size);

void *malloc(size_t size)
{
    void *p = __libc_malloc(size);
    if (p && fill_malloc_on) memset(p, 0xFF, size);
    return p;
}

int fill_malloc_supported(void) { return 1; }
#else
int fill_malloc_supported(void) { return 0; }
#endif
