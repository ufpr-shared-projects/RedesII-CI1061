#ifndef LOGGER_H
#define LOGGER_H

typedef enum LogLevel {
    INFO = 0,
    DEBUG = 1,
    WARNING = 2,
    ERROR = 3
} LogLevel;

void log_msg(LogLevel level, char *msg, ...);

#endif //LOGGER_H
