#ifndef DEBUG_CONFIG_H
#define DEBUG_CONFIG_H

#define DEBUG_ENABLE 0   // 1 = Enable prints, 0 = Disable prints

#if DEBUG_ENABLE
    #define DEBUG_PRINT(...) printf(__VA_ARGS__)
#else
    #define DEBUG_PRINT(...)
#endif

#endif
