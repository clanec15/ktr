#include "./include/traceroute.h"

int resolve(const char *name, struct sockaddr_in *out)
{
	if (name == NULL || out == NULL)
	{
		return -1;
	}

	struct addrinfo hints;
	memset(&hints, 0, sizeof(hints));

	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_RAW;

	struct addrinfo *res = NULL;
	int rc = getaddrinfo(name, NULL, &hints, &res);
	int status = -1;

	if (rc == 0)
	{
		if (res != NULL && res->ai_family == AF_INET)
		{
			*out = *(struct sockaddr_in *)res->ai_addr;
			status = 0;
		} else {
			status = -1;
		}
	}
	else
	{
		fprintf(stderr, "ERROR RESOLVING: %s\n", gai_strerror(rc));
		return -1;
	}
	if(res != NULL) freeaddrinfo(res);
	return status;
}