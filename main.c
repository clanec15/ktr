#include "./include/traceroute.h"

int main(void)
{
    struct ping test;

    printf("Pinging 10.25.2.1...\n");
    if(kittyPing("10.25.2.1", &test, 10) == -1){
        fprintf(stderr, "Error: something went wrong\n");
        return EXIT_FAILURE;
    }
    
    if(test.received > 0){
        printf("Ping Stats:\n");
        printf("Sent Packets: %i\nReceived Packets: %i\nRTT Stats (ms) (min/avg/max): %0.2f/%0.2f/%0.2f\nTTL: %i\nPing Address: %s\nLoss Percentage: %0.2f%%\nSequence Qty: %i\n", test.sent, test.received, test.rtt_min, test.rtt_avg, test.rtt_max, test.ttl, test.addr, test.loss_percentage, test.sequence_qty);
        return EXIT_SUCCESS;
    } else {
        printf("Timeout Error\n");
        printf("Sent Packages: %i\nReceived Packages: %i\nLoss Percentage: %0.2f%%\n", test.sent, test.received, test.loss_percentage);
    }

    

}