#ifndef LOGCFG_H_
#define LOGCFG_H_
#include "SEGGER_RTT.h"

/*================================= Configuration parameters  =================================*/
#ifndef LOGGER_ENABLE
#define LOGGER_ENABLE		1
#endif

#define MULTI_THREAD		0

/*! Private Macros */
#define LEVEL_TRACE	0
#define LEVEL_WARN	1
#define	LEVEL_DEBUG	2
#define	LEVEL_ERROR	3

/*================================= Configurations validation =================================*/
#if MULTI_THREAD
#define LOG_LEVEL		LEVEL_ERROR
#else
#define LOG_LEVEL		LEVEL_WARN
#endif

/*================================= Apply Configurations      =================================*/

#if LOGGER_ENABLE
	#define LOG_DESTRUCTOR()	logDestructor ()

	#if MULTI_THREAD
		#define LOG_CONSTRUCTOR(logOutRes, logLev) logConstructor(logOutRes, logLev)

		#define LOG_TRACE(desc, ...) logInfo(LOGTRACE, LOG_ARGS, desc, ##__VA_ARGS__)
		#define LOG_WARN(desc, ...)  logInfo(LOGWARN , LOG_ARGS, desc, ##__VA_ARGS__)
		#define LOG_DEBUG(desc, ...) logInfo(LOGDEBUG, LOG_ARGS, desc, ##__VA_ARGS__)
		#define LOG_ERROR(desc, ...) logInfo(LOGERROR, LOG_ARGS, desc, ##__VA_ARGS__)
	#else
		#define LOG_CONSTRUCTOR(logOutRes, logLev) logConstructor(logOutRes, LOG_LEVEL)

		#if LEVEL_TRACE >= LOG_LEVEL
			#define LOG_TRACE(desc, ...) SEGGER_RTT_printf(0 ,desc, ##__VA_ARGS__)
		#else
			#define LOG_TRACE(desc, ...)
		#endif

		#if LEVEL_WARN >= LOG_LEVEL
			#define LOG_WARN(desc, ...)  SEGGER_RTT_printf(0 ,desc, ##__VA_ARGS__)
			
		#else
			#define LOG_WARN(desc, ...)
		#endif

		#if LEVEL_DEBUG >= LOG_LEVEL
			#define LOG_DEBUG(desc, ...) SEGGER_RTT_printf(0 ,desc, ##__VA_ARGS__)
		#else
			#define LOG_DEBUG(desc, ...)
		#endif

		#define LOG_ERROR(desc, ...) SEGGER_RTT_printf(0 ,desc, ##__VA_ARGS__)

	#endif
#else
	#define LOG_CONSTRUCTOR(logOutRes, logLev)
	#define LOG_DESTRUCTOR()
	#define LOG_TRACE(desc, ...)
	#define LOG_WARN(desc, ...)
	#define LOG_DEBUG(desc, ...)
	#define LOG_ERROR(desc, ...)
#endif

void log_init(void);

#endif /* LOGCFG_H_ */
