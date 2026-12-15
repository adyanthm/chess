#ifndef NET_H
#define NET_H

#include <stddef.h> // for size_t

typedef enum { NET_OFFLINE, NET_CONNECTING, NET_CONNECTED } NetState;

int         net_init(void);
void        net_shutdown(void); // drop connection + destroy host + deinit ENet

int         host_server(unsigned short port);
int         host_client(void);
int         connect_client(const char *ip, unsigned short port);
void        net_disconnect(void); // drop connection but keep host alive
void        net_close_host(void); // drop connection and destroy host (to switch to client)

// call this every frame
void        net_poll(void);

int         net_send(const char *msg);
int         net_recv(char *out, size_t out_size); // returns 1 if msg was copied else 0

NetState    net_state(void);

int net_local_ip(char *out, size_t size); // return ipv6 address of user

#endif
