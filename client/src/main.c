#include "cJSON.h"
#include "net_client.h"
#include <gccore.h>
#include <network.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wiiuse/wpad.h>

#define MSG_TEXT "hello from wii"

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;

static void console_init_simple(void) {
    VIDEO_Init();
    rmode = VIDEO_GetPreferredMode(NULL);
    xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    console_init(xfb, 20, 20, rmode->fbWidth, rmode->xfbHeight, rmode->fbWidth * VI_DISPLAY_PIX_SZ);
    VIDEO_Configure(rmode);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_SetBlack(false);
    VIDEO_Flush();
    VIDEO_WaitVSync();
}

static bool send_to_me_http(const char *text, const char *name) {
    char local_ip[16] = {0};
    if (if_config(local_ip, NULL, NULL, true, 20) < 0) {
        printf("ERR: reseau indisponible (if_config)\n");
        return false;
    }
    printf("IP Wii: %s\n", local_ip);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "to", name);
    cJSON_AddStringToObject(root, "text", text);
    char *body = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!body)
        return false;

    s32 sock = net_socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (sock < 0) {
        printf("ERR: net_socket (%d)\n", sock);
        free(body);
        return false;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(SERVER_PORT);
    inet_aton(SERVER_IP, &addr.sin_addr);

    if (net_connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("ERR: connexion %s:%d echouee\n", SERVER_IP, SERVER_PORT);
        net_close(sock);
        free(body);
        return false;
    }

    char req[1024];
    int len = snprintf(req, sizeof(req),
                       "POST /api/send HTTP/1.1\r\n"
                       "Host: %s:%d\r\n"
                       "Content-Type: application/json\r\n"
                       "Content-Length: %zu\r\n"
                       "Connection: close\r\n\r\n"
                       "%s",
                       SERVER_IP, SERVER_PORT, strlen(body), body);

    s32 sent = net_send(sock, req, len, 0);
    if (sent < 0) {
        printf("ERR: net_send (%d)\n", sent);
        net_close(sock);
        free(body);
        return false;
    }

    char resp[256] = {0};
    s32 r = net_recv(sock, resp, sizeof(resp) - 1, 0);
    if (r > 0) {
        printf("Reponse serveur:\n%s\n", resp);
    }

    net_close(sock);
    free(body);
    return true;
}

int main(void) {
    console_init_simple();
    WPAD_Init();

    char wii_ip[16] = "N/A";
    net_get_ip(wii_ip, sizeof(wii_ip), false);

    WiiDialog dialogs[20];
    int count = net_get_dialogs(dialogs, 20);
    int selected = 0;

    char status[64] = "Pret.";
    bool status_ok = true;
    bool dirty = true;

    while (true) {
        if (dirty) {
            printf("\x1b[2J\x1b[H"); /* Clear + curseur en haut à gauche */

            /* Bandeau */
            printf("\x1b[36;1m+--------------------------------------------+\x1b[0m\n");
            printf("\x1b[36;1m|\x1b[0m  \x1b[37;1mWIILEGRAM v1.0\x1b[0m          IP: \x1b[33m%-15s\x1b[0m\x1b[36;1m|\x1b[0m\n", wii_ip);
            printf("\x1b[36;1m+--------------------------------------------+\x1b[0m\n\n");

            /* Liste des dialogs */
            printf("  \x1b[37;1mDestinataires (%d) :\x1b[0m\n", count > 0 ? count : 0);
            if (count <= 0) {
                printf("    \x1b[31mAucun dialog charge (appuie sur 1)\x1b[0m\n");
            } else {
                int max_show = count < 10 ? count : 10;
                for (int i = 0; i < max_show; i++) {
                    if (i == selected) {
                        printf("  \x1b[44;37;1m > %-38s \x1b[0m\n", dialogs[i].name);
                    } else {
                        printf("     %-38s\n", dialogs[i].name);
                    }
                }
            }

            /* Message fixe & Statut */
            printf("\n  Message : \x1b[32m\"hello from wii\"\x1b[0m\n");
            printf("  Statut  : %s%s\x1b[0m\n\n",
                   status_ok ? "\x1b[32;1m" : "\x1b[31;1m", status);

            /* Pied de page / Contrôles */
            printf("\x1b[36m----------------------------------------------\x1b[0m\n");
            printf(" [UP/DOWN] Choisir  [A] Envoyer  [1] Refresh\n");
            printf(" [HOME] Quitter\n");

            dirty = false;
        }

        WPAD_ScanPads();
        u32 down = WPAD_ButtonsDown(WPAD_CHAN_0);

        if (down & WPAD_BUTTON_HOME) break;

        if (count > 0 && (down & WPAD_BUTTON_DOWN)) {
            selected = (selected + 1) % count;
            dirty = true;
        }
        if (count > 0 && (down & WPAD_BUTTON_UP)) {
            selected = (selected + count - 1) % count;
            dirty = true;
        }
        if (down & WPAD_BUTTON_1) {
            net_get_ip(wii_ip, sizeof(wii_ip), true);
            count = net_get_dialogs(dialogs, 20);
            selected = 0;
            snprintf(status, sizeof(status),
                     count >= 0 ? "Dialogs mis a jour (%d)" : "ERR: refresh echoue",
                     count);
            status_ok = (count >= 0);
            dirty = true;
        }
        if (down & WPAD_BUTTON_A) {
            const char *target = (count > 0) ? dialogs[selected].name : "me";
            bool ok = send_to_me_http("hello from wii", target);
            snprintf(status, sizeof(status),
                     ok ? "Envoye -> %s" : "ECHEC -> %s", target);
            status_ok = ok;
            dirty = true;
        }

        VIDEO_WaitVSync();
    }

    return 0;
}