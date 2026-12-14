#include "./include/traceroute.h"
#include <math.h>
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

int kittyProbe(int socket_fd, const struct sockaddr_in *dest, uint16_t id, uint16_t seq, struct probe_stats *out, int ttl)
{
    if (out == NULL)
    {
        return -1;
    }

    memset(out, 0, sizeof(*out));

    if (setsockopt(socket_fd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) == -1)
    {
        perror("setsockopt");
        return -1;
    }
    out->rtt = NAN;

    struct timespec t1;
    struct timespec t2;

    char buf[64];
    memset(buf, 0, sizeof(buf));
    struct icmphdr *icmps = (struct icmphdr *)buf;
    // ICMP Setup
    icmps->type = ICMP_ECHO;
    icmps->code = 0;
    icmps->un.echo.id = htons(id);
    icmps->un.echo.sequence = htons(seq);
    icmps->checksum = 0;

    icmps->checksum = checksumICMP(buf, sizeof(buf));

    clock_gettime(CLOCK_MONOTONIC, &t1);

    if (sendto(socket_fd, buf, sizeof(buf), 0, (const struct sockaddr *)dest, sizeof(*dest)) == -1)
    {
        perror("sendto");
        return -1;
    }

    while (1)
    {
        char recvBuf[1024];
        memset(recvBuf, 0, sizeof(recvBuf));
        struct sockaddr_in from;
        socklen_t len = sizeof(from);

        ssize_t n = recvfrom(socket_fd, recvBuf, sizeof(recvBuf), 0, (struct sockaddr *)&from, &len);

        if (n == -1)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                break;
            }
            else
            {
                perror("recvfrom");
                return -1;
            }
        }

        struct iphdr *fromStrc = (struct iphdr *)recvBuf;

        int iphlen = fromStrc->ihl * 4;

        if ((size_t)n < (size_t)(iphlen + sizeof(struct icmphdr)))
        {
            continue;
        }

        struct icmphdr *reply = (struct icmphdr *)(recvBuf + iphlen);

        enum KIND kind = PROBE_NOREPLY;

        switch (reply->type)
        {
        case ICMP_ECHOREPLY:
        {
            if (reply->un.echo.id == htons(id) && reply->un.echo.sequence == htons(seq))
            {
                kind = PROBE_ECHOREPLY;
            }
            else
            {
                continue;
            }
        }
        break;

        case ICMP_TIME_EXCEEDED:
        case ICMP_DEST_UNREACH:
        {
            int embed = iphlen + 8;
            if ((size_t)n >= (embed + sizeof(struct iphdr)))
            {
                struct iphdr *embedHdr = (struct iphdr *)(recvBuf + embed);
                int embIphlen = embedHdr->ihl * 4;
                if (embIphlen >= 20 && (size_t)n >= (embed + embIphlen) + sizeof(struct icmphdr))
                {
                    if (embedHdr->protocol == IPPROTO_ICMP)
                    {
                        struct icmphdr *embedded = (struct icmphdr *)(recvBuf + embed + embIphlen);
                        if (embedded->type == ICMP_ECHO && embedded->un.echo.id == htons(id) && embedded->un.echo.sequence == htons(seq))
                        {
                            if (reply->type == ICMP_TIME_EXCEEDED)
                                kind = PROBE_TIME_EXCEEDED;
                            if (reply->type == ICMP_DEST_UNREACH)
                                kind = PROBE_UNREACHABLE;
                        }
                    }
                    else
                    {
                        break;
                    }
                }
                else
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }
        break;

        default:
            break;
        }

        if (kind == PROBE_NOREPLY)
            continue;

        clock_gettime(CLOCK_MONOTONIC, &t2);
        double rtt = (t2.tv_sec - t1.tv_sec) * 1000.0 + (t2.tv_nsec - t1.tv_nsec) / 1e6;

        inet_ntop(AF_INET, &from.sin_addr, out->recvAddr, sizeof(out->recvAddr));
        out->rtt = rtt;
        out->reply_ttl = fromStrc->ttl;
        out->kind = kind;
        break;
    }

    return 0;
}