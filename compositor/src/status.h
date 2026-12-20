#ifndef STATUS_H_
#define STATUS_H_

typedef enum {
    OK = 0,
    ERR = -1,
    ERR_MEMORY = -2,
    ERR_INIT = -3,
    ERR_OPEN = -4,
    ERR_ARG = -5
} Status;

extern Status status;

const char* status_tostr(Status status);

void print_status(const char* context);

#endif