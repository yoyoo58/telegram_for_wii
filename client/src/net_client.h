#ifndef WIILEGRAM_NET_CLIENT_H
#define WIILEGRAM_NET_CLIENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SERVER_IP   "192.168.100.48"
#define SERVER_PORT 8080

typedef struct {
    int64_t id;
    char name[64];
} WiiDialog;

bool net_get_ip(char *out_ip, size_t out_size, bool force_refresh);
int  net_get_dialogs(WiiDialog *out_dialogs, int max_dialogs);

#endif