#ifndef EVENT_H_
#define EVENT_H_

#include <stdbool.h>

typedef enum {
    EVENT_CUSTOM = 0,
    EVENT_SHUTDOWN_REQ
} EventType;

typedef struct Event {
    EventType type;
} Event;

bool poll_event(Event* event);

#endif