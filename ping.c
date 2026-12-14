#include "./include/traceroute.h"
#include <math.h>

int kittyPing(const char *addrIn, struct ping *out, int Seq_Qty)
{
    if (out == NULL)
    {
        return -1;
    }

    if (Seq_Qty < 1)
    {
        return -1;
    }

    memset(out, 0, sizeof(*out));

    // Raw Socket Setup (ICMP)
    int sfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sfd == -1)
    {
        perror("socket");
        return -1;
    }

    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    // Timeout set with tv
    if (setsockopt(sfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == -1)
    {
        perror("setsockopt");
        close(sfd);
        return -1;
    }

    uint16_t id = (uint16_t)getpid();

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, addrIn, &addr.sin_addr) != 1)
    {
        perror("inet_pton");
        close(sfd);
        return -1;
    }

    int sent = 0;
    int recieved = 0;
    double min = 1e9, max = 0, sum = 0;

    for (int is = 1; is <= Seq_Qty; is++)
    {
        struct probe_stats result;
        if (kittyProbe(sfd, &addr, id, is, &result, 64) != -1)
        {
            sent++;
            if (result.kind == PROBE_ECHOREPLY)
            {
                recieved++;
                sum += result.rtt;
                if (result.rtt < min)
                    min = result.rtt;
                if (result.rtt > max)
                    max = result.rtt;
                snprintf(out->addr, sizeof(out->addr), "%s", result.recvAddr);
                out->ttl = result.reply_ttl;
            }
        }
        else
        {
            close(sfd);
            return -1;
        }

        if (is < Seq_Qty)
        {
            sleep(1);
        }
    }

    if (recieved > 0)
    {
        sum /= recieved;
        out->rtt_avg = sum;
        out->rtt_max = max;
        out->rtt_min = min;
        out->loss_percentage = (sent - recieved) * 100.0 / sent;
    }
    else
    {
        out->rtt_avg = NAN;
        out->rtt_max = NAN;
        out->rtt_min = NAN;
        out->loss_percentage = 100;
    }

    out->sent = out->sequence_qty = sent;
    out->received = recieved;

    close(sfd);
    return 0;
}