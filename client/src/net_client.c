#include "net_client.h"
#include "cJSON.h"

#include <network.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char s_cached_ip[16] = {0};
static bool s_net_ready = false;

bool net_get_ip(char *out_ip, size_t out_size, bool force_refresh) {
    if (!out_ip || out_size == 0) {
        return false;
    }
    out_ip[0] = '\0';

    if (s_net_ready && !force_refresh && s_cached_ip[0] != '\0') {
        snprintf(out_ip, out_size, "%s", s_cached_ip);
        return true;
    }

    char ip_buf[16] = {0};
    /* if_config initialise l'interface si besoin et recupere l'IPv4 locale */
    s32 ret = if_config(ip_buf, NULL, NULL, true, 20);
    if (ret < 0 || ip_buf[0] == '\0' || strcmp(ip_buf, "0.0.0.0") == 0) {
        s_net_ready = false;
        return false;
    }

    snprintf(s_cached_ip, sizeof(s_cached_ip), "%s", ip_buf);
    snprintf(out_ip, out_size, "%s", s_cached_ip);
    s_net_ready = true;
    return true;
}

static char *http_get_body(const char *path) {
    char ip_buf[16] = {0};
    if (!net_get_ip(ip_buf, sizeof(ip_buf), false)) {
        return NULL;
    }

    s32 sock = net_socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (sock < 0) return NULL;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(SERVER_PORT);
    inet_aton(SERVER_IP, &addr.sin_addr);

    if (net_connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        net_close(sock);
        return NULL;
    }

    char req[512];
    int len = snprintf(
        req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Connection: close\r\n\r\n",
        path, SERVER_IP, SERVER_PORT
    );

    if (net_send(sock, req, len, 0) < 0) {
        net_close(sock);
        return NULL;
    }

    size_t cap = 4096, used = 0;
    char *buf = malloc(cap);
    if (!buf) {
        net_close(sock);
        return NULL;
    }

    for (;;) {
        if (used + 1024 >= cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) {
                free(buf);
                net_close(sock);
                return NULL;
            }
            buf = tmp;
        }
        s32 r = net_recv(sock, buf + used, 1023, 0);
        if (r <= 0) break;
        used += (size_t)r;
    }
    buf[used] = '\0';
    net_close(sock);

    // Vérification basique du statut 200
    if (strstr(buf, " 200 ") == NULL) {
        free(buf);
        return NULL;
    }

    // Séparation en-têtes / corps HTTP
    char *body = strstr(buf, "\r\n\r\n");
    if (!body) {
        free(buf);
        return NULL;
    }
    body += 4;

    char *out = strdup(body);
    free(buf);
    return out;
}

int net_get_dialogs(WiiDialog *out_dialogs, int max_dialogs) {
    if (!out_dialogs || max_dialogs <= 0) return -1;

    char *json_str = http_get_body("/api/dialogs?limit=20");
    if (!json_str) return -1;

    cJSON *root = cJSON_Parse(json_str);
    free(json_str);
    if (!root) return -1;
    cJSON *arr = cJSON_IsArray(root)
        ? root
        : cJSON_GetObjectItemCaseSensitive(root, "dialogs");
    if (!cJSON_IsArray(arr)) {
        cJSON_Delete(root);
        return -1;
    }

    int count = 0;
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, arr) {
        if (count >= max_dialogs) break;

        cJSON *id_item = cJSON_GetObjectItemCaseSensitive(entry, "id");
        cJSON *name_item = cJSON_GetObjectItemCaseSensitive(entry, "name");

        if (cJSON_IsNumber(id_item)) {
            out_dialogs[count].id = (int64_t)id_item->valuedouble;
        } else {
            out_dialogs[count].id = 0;
        }

        if (cJSON_IsString(name_item) && name_item->valuestring) {
            snprintf(out_dialogs[count].name, sizeof(out_dialogs[count].name),
                     "%s", name_item->valuestring);
        } else {
            snprintf(out_dialogs[count].name, sizeof(out_dialogs[count].name),
                     "(sans nom)");
        }
        count++;
    }

    cJSON_Delete(root);
    return count;
}