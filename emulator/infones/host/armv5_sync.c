/* single-threaded stand-ins for atomics Zig's ARMv5 libc wants */
#define CAS(n,t) t cas##n(volatile t*p,t o,t v) __asm__("__sync_val_compare_and_swap_" #n); t cas##n(volatile t*p,t o,t v){t c=*p; if(c==o)*p=v; return c;}
#define TAS(n,t) t tas##n(volatile t*p,t v) __asm__("__sync_lock_test_and_set_" #n); t tas##n(volatile t*p,t v){t c=*p; *p=v; return c;}
CAS(1,unsigned char) CAS(2,unsigned short) CAS(4,unsigned int) TAS(1,unsigned char) TAS(2,unsigned short) TAS(4,unsigned int)
