#include "./include/traceroute.h"

int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s [IP]\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct ping test;
    struct traceroute testT;

    if (kittyPing(argv[1], &test, 10) == -1)
    {
        fprintf(stderr, "Error: something went wrong\n");
        return EXIT_FAILURE;
    }

    printf("Pinging %s (%s)...\n", argv[1], test.addr);

    if (test.received > 0)
    {
        printf("Ping Stats:\n");
        printf("Sent Packets: %i\nReceived Packets: %i\nRTT Stats (ms) (min/avg/max): %0.2f/%0.2f/%0.2f\nTTL: %i\nPing Address: %s\nLoss Percentage: %0.2f%%\nSequence Qty: %i\n", test.sent, test.received, test.rtt_min, test.rtt_avg, test.rtt_max, test.ttl, test.addr, test.loss_percentage, test.sequence_qty);
    }
    else
    {
        printf("Timeout Error\n");
        printf("Sent Packets: %i\nReceived Packets: %i\nLoss Percentage: %0.2f%%\n", test.sent, test.received, test.loss_percentage);
    }

    printf("Tracerouting to %s (%s)...\n", argv[1], test.addr);
    if (kittyTraceroute(argv[1], &testT) == -1)
    {
        fprintf(stderr, "Error: something went wrong\n");
        return EXIT_FAILURE;
    }

    printf("Traceroute stats:\n");
    printf("Hop No.\t\t\t Hop Addr.\t\t\t   Probes (ms)\n");
    if (testT.hop_count > 0)
    {
        for (int hop = 0; hop < testT.hop_count; hop++)
        {
            struct hop currHop = testT.hops[hop];

            const char *lastAddr = "";

            printf("%-8i\t\t ", currHop.number);

            for (int probe = 0; probe < PROBE_QTY; probe++)
            {
                if (currHop.hop_addrs[probe][0] != '\0' && strcmp(lastAddr, currHop.hop_addrs[probe]))
                {
                    printf("%-16s\t\t ", currHop.hop_addrs[probe]);
                    lastAddr = currHop.hop_addrs[probe];
                }
                if (isnan(currHop.rtt[probe]))
                {
                    printf("%-5c\t", '*');
                }
                else
                {
                    printf("%8.3fms\t", currHop.rtt[probe]);
                }
            }
            printf("\n");
        }
    }
    else
    {
        printf("ERROR\n");
    }

    return EXIT_SUCCESS;
}