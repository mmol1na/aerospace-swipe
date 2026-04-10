#ifndef AEROSPACE_H
#define AEROSPACE_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

#define AEROSPACE_RECONNECT_INTERVAL 50

typedef struct aerospace aerospace;

aerospace* aerospace_new(const char* socketPath);
int aerospace_ensure_connected(aerospace* client);
void aerospace_close(aerospace* client);

char* aerospace_switch(aerospace* client, const char* direction);
char* aerospace_workspace(aerospace* client, int wrap_around, const char* ws_command, const char* stdin_payload);
char* aerospace_list_workspaces(aerospace* client, bool include_empty);

#endif
