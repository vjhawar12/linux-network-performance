#ifndef LOG_H
#define LOG_H

#ifdef ENABLE_LOGGING
    #define LOG(fmt, ...) printf("%s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__)
#else
    #define LOG(...)
#endif

#endif