#include "net.h"
#include <stdio.h>
#include <string.h>

#define PORT 1234
#define TICK_MS 10
#define SECONDS(s) ((s) * 1000 / TICK_MS)

#ifdef _WIN32
  #include <windows.h>
  static void sleep_ms(unsigned ms) { Sleep(ms); }
#else
  #include <time.h>
  static void sleep_ms(unsigned ms) {
      struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
      nanosleep(&ts, NULL);
  }
#endif

static int run_server(void) {
    if (host_server(PORT) != 0) return 1;
    printf("[server] listening on port %d\n", PORT);

    char msg[128];
    for (int i = 0; i < SECONDS(60); i++) {
        net_poll();

        if (net_recv(msg, sizeof msg)) {
            printf("[server] got: %s\n", msg);
            net_send("e7e5");                 
            printf("[server] sent: %s\n", "e7e5");
            for (int j = 0; j < SECONDS(1); j++) {
                // keeps polling so that reply gets flushed
                net_poll();
                sleep_ms(TICK_MS);
            }
            return 0;
        }
        sleep_ms(TICK_MS);
    }
    printf("[server] timed out waiting for a message\n");
    return 1;
}

static int run_client(const char *ip) {
    if (host_client() != 0) return 1;
    if (connect_client(ip, PORT) != 0) return 1;
    printf("[client] connecting to %s:%d...\n", ip, PORT);

    /* wait for CONNECT event */
    for (int i = 0; i < SECONDS(5) && net_state() == NET_CONNECTING; i++) {
        net_poll();
        sleep_ms(TICK_MS);
    }

    if (net_state() != NET_CONNECTED) {
        printf("[client] could not connect\n");
        return 1;
    }

    net_send("e2e4");
    printf("[client] sent: e2e4\n");

    /* wait for the server's reply */
    char msg[128];
    for (int i = 0; i < SECONDS(5); i++) {
        net_poll();
        if (net_recv(msg, sizeof msg)) {
            printf("[client] got: %s\n", msg);
            return 0;
        }
        sleep_ms(TICK_MS);
    }
    printf("[client] no reply\n");
    return 1;
}

int main(int argc, char **argv){
    if (argc < 2) {
        printf("Usage: nettest server\n"
               "       nettest client [ip] (default 127.0.0.1)\n");
        return 1;
    }

    if (net_init() != 0) return 1;

    int rc;
    if (strcmp(argv[1], "server") == 0)
        rc = run_server();
    else if (strcmp(argv[1], "client") == 0)
        rc = run_client(argc > 2 ? argv[2] : "127.0.0.1");
    else {
        printf("unknown mode: %s\n", argv[1]);
        rc = 1;
    }
    
    net_shutdown();
    printf("done (rc=%d)\n", rc);
    return rc;
}
