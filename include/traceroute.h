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


uint16_t checksumICMP(const void *data, int length);
int kittyPing(const char *addr, struct ping* out, int Seq_Qty);



#endif

