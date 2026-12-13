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

uint16_t checksumICMP(const void *data, int length)
{
    uint32_t acc = 0x00000000;

    const uint16_t *ptr = data;

    while (length >= 2)
    {
        acc += *ptr;
        ptr++;
        length -= 2;
    }

    if (length == 1)
    {
        acc += *(const uint8_t *)ptr;
    }

    while (acc >> 16)
    {
        acc = (acc & 0xFFFF) + (acc >> 16);
    }

    return (uint16_t)~acc;
}

int main(void)
{

    // Raw Socket Setup (ICMP)
    int sfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sfd == -1)
    {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    // Timeout set with tv
    if (setsockopt(sfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == -1)
    {
        perror("setsockopt");
        close(sfd);
        return EXIT_FAILURE;
    }

    char buf[64];
    memset(buf, 0, sizeof(buf));
    struct icmphdr *icmps = (struct icmphdr *)buf;
    uint16_t id = (uint16_t)getpid();
    printf("Sent ID: %u\n", id);
    // ICMP Setup
    icmps->type = ICMP_ECHO;
    icmps->code = 0;
    icmps->un.echo.id = htons(id);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, "1.1.1.1", &addr.sin_addr) != 1)
    {
        perror("inet_pton");
        close(sfd);
        return EXIT_FAILURE;
    }

    int sent = 0; int recieved = 0;

    for (int is = 1; is <= 4; is++)
    {
        struct timespec t1;
        struct timespec t2;
        icmps->un.echo.sequence = htons(is);
        icmps->checksum = 0;

        icmps->checksum = checksumICMP(buf, sizeof(buf));

        clock_gettime(CLOCK_MONOTONIC, &t1);

        if (sendto(sfd, buf, sizeof(buf), 0, (struct sockaddr *)&addr, sizeof(addr)) == -1)
        {
            perror("sendto");
            close(sfd);
            return EXIT_FAILURE;
        }

        sent++;

        while (1)
        {
            char recvBuf[1024];
            memset(recvBuf, 0, sizeof(recvBuf));
            struct sockaddr_in from;
            socklen_t len = sizeof(from);

            ssize_t n = recvfrom(sfd, recvBuf, sizeof(recvBuf), 0, (struct sockaddr *)&from, &len);

            if (n == -1)
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                {
                    printf("Request Timed Out\n");
                    break;
                }
                else
                {
                    perror("recvfrom");
                    close(sfd);
                    return EXIT_FAILURE;
                }
            }

            struct iphdr *fromStrc = (struct iphdr *)recvBuf;

            int iphlen = fromStrc->ihl * 4;

            if ((size_t)n < (size_t)(iphlen + sizeof(struct icmphdr)))
            {
                continue;
            }

            struct icmphdr *reply = (struct icmphdr *)(recvBuf + iphlen);
            char str[INET_ADDRSTRLEN];

            if (reply->type != ICMP_ECHOREPLY || reply->un.echo.id != htons(id) || reply->un.echo.sequence != htons(is))
            {
                continue;
            }

            recieved++;

            clock_gettime(CLOCK_MONOTONIC, &t2);
            double rtt = (t2.tv_sec - t1.tv_sec) * 1000.0 + (t2.tv_nsec - t1.tv_nsec) / 1e6;

            printf("Received %zd Bytes\n", n);

            inet_ntop(AF_INET, &from.sin_addr, str, sizeof(str));

            printf("Type: %u\n", reply->type);
            printf("ID: %u\n", ntohs(reply->un.echo.id));
            printf("Sequence: %u\n", ntohs(reply->un.echo.sequence));
            printf("TTL: %u\n", fromStrc->ttl);
            printf("Address: %s\n", str);
            printf("RTT: %0.3f\n", rtt);
            sleep(1);
            break;
            
        }
        
        
        
    }

    printf("Sent: %i --- Recevied %i\n", sent, recieved);

    close(sfd);
    return EXIT_SUCCESS;
}