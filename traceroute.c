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




int kittyPing(const char *addrIn, struct ping* out, int Seq_Qty)
{
    if(out == NULL){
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

    char buf[64];
    memset(buf, 0, sizeof(buf));
    struct icmphdr *icmps = (struct icmphdr *)buf;
    uint16_t id = (uint16_t)getpid();
    // ICMP Setup
    icmps->type = ICMP_ECHO;
    icmps->code = 0;
    icmps->un.echo.id = htons(id);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, addrIn, &addr.sin_addr) != 1)
    {
        perror("inet_pton");
        close(sfd);
        return -1;
    }

    int sent = 0; int recieved = 0;
    double min = 1e9, max = 0, sum = 0;

    for (int is = 1; is <= Seq_Qty; is++)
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
            return -1;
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
                    break;
                }
                else
                {
                    perror("recvfrom");
                    close(sfd);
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
            char str[INET_ADDRSTRLEN];

            if (reply->type != ICMP_ECHOREPLY || reply->un.echo.id != htons(id) || reply->un.echo.sequence != htons(is))
            {
                continue;
            }

            recieved++;
            
            



            clock_gettime(CLOCK_MONOTONIC, &t2);
            double rtt = (t2.tv_sec - t1.tv_sec) * 1000.0 + (t2.tv_nsec - t1.tv_nsec) / 1e6;
            sum+=rtt; 
            if(rtt < min) min = rtt;
            if(rtt > max) max = rtt;
            

            inet_ntop(AF_INET, &from.sin_addr, str, sizeof(str));
            out -> ttl = fromStrc -> ttl;
            snprintf(out -> addr, sizeof(out->addr), "%s", str);
            sleep(1);
            break;
            
        }
        
        
        
    }

    if(recieved > 0){
        sum/=recieved; 
        out -> rtt_avg = sum;
        out -> rtt_max = max;
        out -> rtt_min = min;
        out -> loss_percentage = (sent - recieved) * 100.0 / sent;
    } else {
        out -> rtt_avg = NAN;
        out -> rtt_max = NAN;
        out -> rtt_min = NAN;
        out -> loss_percentage = 100;
    }

    
    out -> sent = out -> sequence_qty = sent;
    out -> received = recieved;
    
    

    close(sfd);
    return 0;
}