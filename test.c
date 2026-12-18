#include "./include/traceroute.h"

int main(int argc, char *argv[])
{
	if(argc < 2){
		fprintf(stderr, "Usage %s [ADDRESS]\n", argv[0]);
		return EXIT_FAILURE;
	}

	struct sockaddr_in test;
	memset(&test, 0, sizeof(test));

	if(resolve(argv[1], &test) == -1){
		return EXIT_FAILURE;
	} else {
		char buf[INET_ADDRSTRLEN];
		if(inet_ntop(AF_INET, &test.sin_addr, buf, sizeof(buf)) == NULL){
			perror("inet_ntop");
			return EXIT_FAILURE;
		}
		printf("Resolved: %s\n", buf);
	}

	return EXIT_SUCCESS;
	
}