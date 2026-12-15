#define ENET_IMPLEMENTATION
#include "enet.h"
#include "net.h"
#include <stdio.h>
#include <string.h>

#define NET_MSG_LIMIT 128

static ENetHost *host = NULL; // can be server / client.
static ENetPeer *peer = NULL;
static NetState state = NET_OFFLINE;

static char inbox[NET_MSG_LIMIT];
static int has_msg = 0; // 0 if no, 1 if yes

NetState net_state(void) { return state; }

int net_init(void){
    if (enet_initialize () != 0) {
        fprintf(stderr, "An error occurred while initializing ENet.\n");
        return -1;
    }
    return 0;
}

int host_server(unsigned short port){ 
    /* Hosts the game server at localhost:1234 */
    if (host) return -1;

    ENetAddress address;
    memset(&address, 0, sizeof address);
    address.host = ENET_HOST_ANY;
    address.port = port;

    host = enet_host_create(& address /* the address to bind the server host to */, 
            1      /* allow up to 1 client (Chess games are 1v1)*/,
            2      /* allow up to 2 channels to be used, 0 and 1 */,
            0      /* assume any amount of incoming bandwidth */,
            0      /* assume any amount of outgoing bandwidth */);

    if (host == NULL) {
        fprintf (stderr, "An error occurred while trying to create an ENet server host.\n");
        return -1;
    }

    return 0;
}

int host_client(void){
    if (host) return -1;

    host = enet_host_create (NULL /* create a client host */,
            1 /* only allow 1 outgoing connection */,
            2 /* allow up 2 channels to be used, 0 and 1 */,
            0 /* assume any amount of incoming bandwidth */,
            0 /* assume any amount of outgoing bandwidth */);

    if (host == NULL) {
        fprintf (stderr, "An error occurred while trying to create an ENet client host.\n");
        return -1;
    }

    return 0;
}

int connect_client(const char *ip, unsigned short port){
    if (!host) return -1;

    ENetAddress address;
    memset(&address, 0, sizeof address);
    state = NET_CONNECTING;
    if (enet_address_set_host(&address, ip) != 0) {
        fprintf(stderr, "Bad address: %s\n", ip);
        state = NET_OFFLINE;
        return -1;
    }

    address.port = port;
    peer = enet_host_connect(host, &address, 2, 0);
    if (peer == NULL){
        fprintf(stderr, "No available peers for connection\n");
        state = NET_OFFLINE;
        return -1;
    }

    return 0;
}

void net_poll(void) {
    if (!host) return;

    ENetEvent event;
    while (enet_host_service(host, &event, 0) > 0) {
        switch (event.type) {

        case ENET_EVENT_TYPE_CONNECT:
            // Server: a client just connected. Client: our connect succeeded.
            peer = event.peer;
            has_msg = 0;
            printf("Connected\n");
            state = NET_CONNECTED;
            break;

        case ENET_EVENT_TYPE_RECEIVE: {
            size_t len = event.packet->dataLength;
            if (len > 0 && len < NET_MSG_LIMIT && !has_msg) {
                memcpy(inbox, event.packet->data, len);
                inbox[len - 1] = '\0';
                has_msg = 1;
            }
            enet_packet_destroy(event.packet);
            break;
        }

        case ENET_EVENT_TYPE_DISCONNECT:
            printf("Disconnected\n");
            peer = NULL;
            has_msg = 0;
            state = NET_OFFLINE;
            break;

        default:
            break;
        }
    }
}

void net_disconnect(void){

    /*     
     * net_disconnect() ends the connection to the opponent.    
     * The host stays alive and we could connect again          
     * (new game, rematch, etc without initializing again).                       
    */

    if (!peer || !host) return;

    enet_peer_disconnect(peer, 0);
    ENetEvent event;

    while (enet_host_service(host, &event, 1000) > 0){
        if (event.type == ENET_EVENT_TYPE_RECEIVE)
            enet_packet_destroy(event.packet);
        else if (event.type == ENET_EVENT_TYPE_DISCONNECT)
            break;
    }
    
    enet_peer_reset(peer);
    peer = NULL;
    state = NET_OFFLINE;
}

void net_close_host(void){
    /*
     * In case you want to stop hosting and join someone else's game
    */

    net_disconnect();
    if (host) {
        enet_host_destroy(host);
        host = NULL;
    }
}

void net_shutdown(void){
    /* 
     * Disconnects, destroys host, deinits the library, performs cleanup.
     * Used when program exits
    */
    net_close_host();
    enet_deinitialize();
}

int net_send(const char *msg){
    if (state != NET_CONNECTED || !peer) return -1;

    ENetPacket *packet = enet_packet_create(msg, strlen(msg) + 1, ENET_PACKET_FLAG_RELIABLE);

    if (!packet) return -1;

    if (enet_peer_send(peer, 0, packet) != 0){
        enet_packet_destroy(packet);
        return -1;
    }

    return 0;
}

int net_recv(char *out, size_t out_size) {
    if (!has_msg || out_size == 0) return 0;
    strncpy(out, inbox, out_size - 1);
    out[out_size - 1] = '\0';
    has_msg = 0;
    return 1;
}

int net_local_ip(char *out, size_t size) {
    ENetSocket s = enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
    if (s == ENET_SOCKET_NULL) return 0;
    enet_socket_set_option(s, ENET_SOCKOPT_IPV6_V6ONLY, 0);

    ENetAddress to = {0}, me = {0};
    to.port = 53;
    char ip[64];
    int ok = enet_address_set_host(&to, "2001:4860:4860::8888") == 0 &&
             enet_socket_connect(s, &to) == 0 &&   // sends nothing for UDP
             enet_socket_get_address(s, &me) == 0 &&
             enet_address_get_host_ip_new(&me, ip, sizeof ip) == 0;
    enet_socket_destroy(s);
    if (!ok) return 0;

    // IPv4 may come back as "::ffff:192.168.1.5"
    const char *p = strncmp(ip, "::ffff:", 7) == 0 ? ip + 7 : ip;
    snprintf(out, size, "%s", p);
    return 1;
}
