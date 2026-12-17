// LLVM emits these ARM helpers for aligned structure copies in the QEMU lab.
// Use the guest libc, never a second allocator or a full replacement runtime.
#include <string.h>
void __aeabi_memcpy8(void *dst, const void *src, size_t bytes) { memcpy(dst, src, bytes); }
void __aeabi_memclr8(void *dst, size_t bytes) { memset(dst, 0, bytes); }
