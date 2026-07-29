#ifndef NEABL_UTILS_LOG_H
#define NEABL_UTILS_LOG_H
#include "../hardware/uart.h"
#include "../common/preprocessing.h"



/*
LOG_PRINT outputs to the logging stream (puts equivalent), all other ones are just formatting
LOG_BRIEF is the most basic message with only the log type and message
LOG_CTX allows the includsion of relevant context to the log, i.e. line number, etc.
LOG_NORMAL and LOG_DETAIL include various levels on context
When SHORT_LOGS is defined then all logs with context get their context ignored.
The reason for having seperate versions of LOG_NORMAL and LOG_DETAIL for
when SHORT_LOGS is defined/undefined is to avoid unecessary context
lookups when SHORT_LOGS is defined.
All LOG macros can have an optional boolean argument (true/false or 1/0) which controls if
the log should include a new line. If no argument is given then a new line character is appended.
If the optional argument is true/1 then it will append a new line character.
If the optional argument is false/0 then it will not append a new line characters.
The primary reason for this is to allow log message interpolation from runtime values.
E.g. the CPU mode to be included in a log while still keeping the format.
*/


#define LOG_PRINT(str) uart_writestr((u8*)str)
// Print at most n characters
#define LOG_NPRINT(str, n) uart_writestrn((u8*)str, n);
#define INTERNAL_LOG_INCLUDE_NL_EVAL "\n"
#define INTERNAL_LOG_INCLUDE_NL_EVAL1 "\n"
#define INTERNAL_LOG_INCLUDE_NL_EVALtrue "\n"
#define INTERNAL_LOG_INCLUDE_NL_EVAL0 ""
#define INTERNAL_LOG_INCLUDE_NL_EVALfalse ""
#define INTERNAL_LOG_INCLUDE_NL(...) INTERNAL_LOG_INCLUDE_NL_EVAL##__VA_ARGS__
// By dividing it into two prints we can significantly reduce the space used
// for strings since otherwise every message string would include type even though
// most of the time it is the same.
#define LOG_BRIEF(type, message, ...) LOG_PRINT(type ": ");LOG_PRINT(message INTERNAL_LOG_INCLUDE_NL(__VA_ARGS__) ) 

#ifdef SHORT_LOGS
#define LOG_CTX(context, type, message, ...) LOG_BRIEF(type, message,  __VA_OPT__(,) __VA_ARGS__)
#define LOG_NORMAL(type, message, ...) LOG_BRIEF(type, message,  __VA_OPT__(,) __VA_ARGS__)
#define LOG_DETAIL(type, message, ...)  LOG_BRIEF(type, message,  __VA_OPT__(,) __VA_ARGS__)
#else
#define LOG_CTX(context, type, message, ...) LOG_BRIEF("[" context "] " type, message  __VA_OPT__(,) __VA_ARGS__)
#define LOG_NORMAL(type, message, ...) LOG_CTX(__FILE_NAME__, type, message __VA_OPT__(,) __VA_ARGS__)
#define LOG_DETAIL(type, message, ...)  LOG_CTX(__FILE__ ":" PREPRO_TOSTRING(__LINE__), type, message  __VA_OPT__(,) __VA_ARGS__)
#endif

#ifdef DEBUG
#define LOG_DEBUG(message, ...) LOG_NORMAL("D", message  __VA_OPT__(,) __VA_ARGS__)
#else
#define LOG_DEBUG(message, ...)
#endif

#define LOG_INFO(message, ...) LOG_NORMAL("I", message  __VA_OPT__(,) __VA_ARGS__)
#define LOG_WARN(message, ...) LOG_NORMAL("W", message  __VA_OPT__(,) __VA_ARGS__)
#define LOG_ERROR(message, ...) LOG_DETAIL("E", message  __VA_OPT__(,) __VA_ARGS__)
#define LOG_FATAL(message, ...) LOG_DETAIL("F", message  __VA_OPT__(,) __VA_ARGS__)

#endif

