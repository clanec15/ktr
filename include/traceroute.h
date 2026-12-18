#ifndef TRACEROUTE_H
#define TRACEROUTE_H
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <arpa/inet.h>
#include <errno.h>
#include <math.h>
#include <netdb.h>

#define MAX_HOPS 30
#define PROBE_QTY 5
#define MAX_TIMEOUT_USEC_TR 50000
#define MAX_TIMEOUT_SEC_PING 1

enum HOPSTATUS
{
    HOP_NOREPLY,
    HOP_DESTINATION,
    HOP_ROUTER
};

enum KIND
{
    PROBE_NOREPLY,
    PROBE_ECHOREPLY,
    PROBE_TIME_EXCEEDED,
    PROBE_UNREACHABLE
};

struct ping
{
    int sent;
    int received;
    double rtt_min, rtt_max, rtt_avg;
    int ttl;
    char addr[INET_ADDRSTRLEN];
    double loss_percentage;
    int sequence_qty;
};

struct hop
{
    char hop_addrs[PROBE_QTY][INET_ADDRSTRLEN];
    double rtt[PROBE_QTY];
    enum HOPSTATUS status;
    int number;
};

struct traceroute
{
    struct hop hops[MAX_HOPS];
    int hop_count;
};

struct probe_stats
{
    int kind;
    char recvAddr[INET_ADDRSTRLEN];
    double rtt;
    int reply_ttl;
};

uint16_t checksumICMP(const void *data, int length);
int kittyPing(const char *addr, struct ping *out, int Seq_Qty);
int kittyProbe(int socket_fd, const struct sockaddr_in *dest, uint16_t id, uint16_t seq, struct probe_stats *out, int ttl);
int kittyTraceroute(const char *addr, struct traceroute *out);
int resolve(const char *name, struct sockaddr_in *out);

#endif
