#include "./include/traceroute.h"

int main(int argc, char *argv[])
{

    if(argc < 1){
        frpintf("Usage: %s");
    }

    struct ping test;
    struct traceroute testT;
    printf("Pinging 127.0.0.1 ...\n");
    if (kittyPing("127.0.0.1", &test, 10) == -1)
    {
        fprintf(stderr, "Error: something went wrong\n");
        return EXIT_FAILURE;
    }

    if (test.received > 0)
    {
        printf("Ping Stats:\n");
        printf("Sent Packets: %i\nReceived Packets: %i\nRTT Stats (ms) (min/avg/max): %0.2f/%0.2f/%0.2f\nTTL: %i\nPing Address: %s\nLoss Percentage: %0.2f%%\nSequence Qty: %i\n", test.sent, test.received, test.rtt_min, test.rtt_avg, test.rtt_max, test.ttl, test.addr, test.loss_percentage, test.sequence_qty);
        return EXIT_SUCCESS;
    }
    else
    {
        printf("Timeout Error\n");
        printf("Sent Packages: %i\nReceived Packages: %i\nLoss Percentage: %0.2f%%\n", test.sent, test.received, test.loss_percentage);
    }

    printf("Tracerouting to 127.0.0.1 ...\n");
    if(kittyTraceroute("127.0.0.1", &testT) == -1){
        fprintf(stderr, "Error: something went wrong\n");
        return EXIT_FAILURE;
    }

    if(testT.hop_count > 0 && testT.hop_count < MAX_HOPS){
        printf("Traceroute stats:\n");
        
    }
}