#include "status.h"

#include <stdio.h>
#include <string.h>

Status status = OK;

void print_status(const char* context) {
    if (!context || !strlen(context)) {
        if (status < 0) {
            print_status("Error");
        } else {
            print_status("Info");
        }

        return;
    }

    fprintf(stderr, "%s: %s\n", context, status_tostr(status));
}

const char* status_tostr(Status status) {
    switch (status) {
        case OK:
            return "OK";

        case ERR_MEMORY:
            return "out of memory";

        case ERR_INIT:
            return "general initialisation failure";

        case ERR_OPEN:
            return "file access error";

        case ERR_ARG:
            return "invalid argument value";

        default:
            return "general error";
    }
}