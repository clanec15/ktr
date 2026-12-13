#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <netinet/ip_icmp.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/time.h>
#include <string.h>
#include <arpa/inet.h>


uint16_t checksumICMP(const void *data, int length){
    uint32_t acc = 0x00000000;

    const uint16_t *ptr = data;

    while(length >= 2)
    {
        acc += *ptr;
        ptr++;
        length -= 2;
    }

    if(length == 1){
        acc += *(const uint8_t *)ptr;
    }

    while(acc >> 16){
        acc = (acc & 0xFFFF) + (acc >> 16);
    }

    return (uint16_t)~acc;
}


int main(void)
{

    //Raw Socket Setup (ICMP)
    int sfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              
    if(sfd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct timeval tv; tv.tv_sec = 1; tv.tv_usec = 0;
    //Timeout set with tv
    if(setsockopt(sfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == -1){
        perror("setsockopt");
        close(sfd);
        return EXIT_FAILURE;
    }


    char buf[64]; memset(buf, 0, sizeof(buf));
    struct icmphdr *icmps = (struct icmphdr *)buf;

    //ICMP Setup
    icmps -> type = ICMP_ECHO;
    icmps -> code = 0;
    icmps -> un.echo.id = htons(getpid());
    icmps -> un.echo.sequence = htons(1);
    icmps -> checksum = 0;

    icmps -> checksum = checksumICMP(buf, sizeof(buf));


    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    if(inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1){
        perror("inet_pton");
        close(sfd);
    }

    
    if(sendto(sfd, buf, sizeof(buf), 0, (struct sockaddr *)&addr, sizeof(addr)) == -1){
        perror("sendto");
        close(sfd);
    }


    close(sfd);
    return EXIT_SUCCESS;
}