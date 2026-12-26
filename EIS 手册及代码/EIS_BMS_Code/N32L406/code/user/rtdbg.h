/*
 * rtdbg.h - No-op stub for N32L406 V3 test build
 * RTT currently causes HardFault on this chip; all log macros are disabled.
 */

#ifndef RT_DBG_H__
#define RT_DBG_H__

#define DBG_ERROR           0
#define DBG_WARNING         1
#define DBG_INFO            2
#define DBG_LOG             3

#ifndef DBG_SECTION_NAME
#define DBG_SECTION_NAME    "DBG"
#endif

#define LOG_D(...)
#define LOG_I(...)
#define LOG_W(...)
#define LOG_E(...)
#define LOG_RAW(...)

#endif /* RT_DBG_H__ */