#include "game.h"
#include "net.h"
#include "raylib.h"
#include <string.h>

#define PORT 1234
#define WIN  900

typedef enum { SCREEN_MENU, SCREEN_JOIN, SCREEN_CONNECTING, SCREEN_HOST, SCREEN_GAME } Screen;
static Screen screen = SCREEN_MENU;

static char ip[64] = "127.0.0.1";
static const char *status = "";
static double connect_started;
static char my_addr[64];   // empty until looked up

const char *dots[] = { "", ".", "..", "..." };

/* ----- WIDGETS ----- */

static void text_center(const char *s, int y, int size, Color c) {
    DrawText(s, (WIN - MeasureText(s, size)) / 2, y, size, c);
}

static bool button(const char *label, int y) {
    Rectangle r = { 250, y, 400, 70 };
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? (Color){245, 246, 130, 255} : (Color){235, 236, 208, 255});
    DrawRectangle(r.x, r.y + r.height, r.width, 6, (Color){115, 149, 82, 255});
    text_center(label, y + 20, 30, (Color){48, 46, 43, 255});
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void go_menu(const char *why) {
    net_close_host();
    status = why;
    screen = SCREEN_MENU;
}

/* ----- SCREENS  ----- */

static void menu_screen(void) {
    text_center("Chess", 150, 90, RAYWHITE);

    if (button("Play on this PC", 320)) {
        start_local();
        screen = SCREEN_GAME;
    } else if (button("Host a game", 420)) {
        net_close_host();
        if (host_server(PORT) == 0) { status = ""; screen = SCREEN_HOST; }
        else status = "Could not host. Is port 1234 in use?";
    } else if (button("Join a game", 520)) {
        status = "";
        screen = SCREEN_JOIN;
    }

    text_center(status, 650, 22, ORANGE);
}

static void add_ip_char(int c) {
    size_t len = strlen(ip);
    if (c > ' ' && c < 127 && c != '[' && c != ']' && len < sizeof ip - 1) {
        ip[len] = (char)c;
        ip[len + 1] = '\0';
    }
}

static void edit_ip(void) {
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
        add_ip_char(c);

    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V)) {
        const char *clip = GetClipboardText();
        for (; clip && *clip; clip++) add_ip_char((unsigned char)*clip);
    }

    size_t len = strlen(ip);
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && len > 0)
        ip[len - 1] = '\0';
}

static void join_screen(void) {
    edit_ip();

    text_center("Join a game", 200, 50, RAYWHITE);
    text_center("Host's IP address", 290, 22, GRAY);

    int fs = 30;
    while (fs > 12 && MeasureText(ip, fs) > 460) fs--;

    DrawRectangle(200, 325, 500, 70, RAYWHITE);
    DrawText(ip, 220, 360 - fs / 2, fs, BLACK);
    if ((int)(GetTime() * 2) % 2 == 0)
        DrawRectangle(224 + MeasureText(ip, fs), 360 - fs / 2, 3, fs, BLACK);

    bool connect = button("Connect", 430) || IsKeyPressed(KEY_ENTER);
    bool back    = button("Back", 530)    || IsKeyPressed(KEY_ESCAPE);
    text_center(status, 650, 22, ORANGE);

    if (back) {
        go_menu("");
    } else if (connect) {
        net_close_host();
        if (host_client() == 0 && connect_client(ip, PORT) == 0) {
            status = "";
            connect_started = GetTime();
            screen = SCREEN_CONNECTING;
        } else {
            net_close_host();
            status = "Could not use that address";
        }
    }
}

static void connecting_screen(void) {
    text_center(TextFormat("Connecting to %s%s", ip, dots[(int)(GetTime() * 2) % 4]), 300, 36, RAYWHITE);
    bool cancel = button("Cancel", 430) || IsKeyPressed(KEY_ESCAPE);

    char msg[128];
    if (net_recv(msg, sizeof msg) && strcmp(msg, "start b") == 0) {
        start_online(SIDE_BLACK);
        screen = SCREEN_GAME;
    } else if (cancel) {
        go_menu("");
    } else if (GetTime() - connect_started > 5.0) {
        net_close_host();
        status = "No answer. Check the address.";
        screen = SCREEN_JOIN;
    }
}

static void host_screen(void) {

    if (my_addr[0] == '\0')
        net_local_ip(my_addr, sizeof my_addr);

    text_center(TextFormat("Waiting for opponent%s", dots[(int)(GetTime() * 2) % 4]),
                280, 36, RAYWHITE);
    text_center("Share your IPv4 or IPv6 address with them.", 350, 25, GRAY);

    int w = MeasureText(my_addr, 25);
    Rectangle r = { (WIN - w) / 2, 385, w, 20 };
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawText(my_addr, r.x, r.y, 25, hover ? DARKBLUE : DARKGRAY);

    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        SetClipboardText(my_addr);

    bool cancel = button("Cancel", 430) || IsKeyPressed(KEY_ESCAPE);

    if (cancel) {
        go_menu("");
    } else if (net_state() == NET_CONNECTED && net_send("start b") == 0) {
        start_online(SIDE_WHITE);   // host = white for now
        screen = SCREEN_GAME;
    }
}

int main(void){
    SetTraceLogLevel(LOG_NONE);
    InitWindow(WIN, WIN, "Chess");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60); // 60 fps because animations.
    load_pieces();
    if (net_init() != 0) status = "Networking is unavailable";
    while (!WindowShouldClose()) {
        net_poll();

        BeginDrawing();
        ClearBackground((Color){48, 46, 43, 255});
        switch (screen) {
            case SCREEN_MENU:       menu_screen();       break;
            case SCREEN_JOIN:       join_screen();       break;
            case SCREEN_CONNECTING: connecting_screen(); break;
            case SCREEN_HOST:       host_screen();       break;
            case SCREEN_GAME:       game_frame();        break;
        }
        EndDrawing();
    }
    net_shutdown();
    unload_pieces(); 
    CloseWindow();
    return 0;
}
