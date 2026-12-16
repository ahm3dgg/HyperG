#include "Logger.hpp"
#include <stdarg.h>
#include <wdm.h>

void Logger::Log(const char* Message, ...)
{
	va_list args;
	va_start(args, Message);

	vDbgPrintExWithPrefix(
		"[+] ",
		DPFLTR_IHVDRIVER_ID,
		DPFLTR_ERROR_LEVEL,
		Message,
		args
	);

	va_end(args);
}

void Logger::LogAndPause(const char* Message, ...)
{
	Log(Message);
	__debugbreak();
}
