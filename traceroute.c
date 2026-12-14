#include "./include/traceroute.h"
#include <stdbool.h>

int kittyTraceroute(const char *addrIN, struct traceroute *out)
{
	if (out == NULL)
	{
		return -1;
	}

	memset(out, 0, sizeof(*out));

	int socket_fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (socket_fd == -1)
	{
		perror("socket");
		return -1;
	}

	struct timeval tv;
	tv.tv_sec = 0;
	tv.tv_usec = 300000;
	// Timeout set with tv
	if (setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == -1)
	{
		perror("setsockopt");
		close(socket_fd);
		return -1;
	}

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));

	addr.sin_family = AF_INET;
	if (inet_pton(AF_INET, addrIN, &addr.sin_addr) != 1)
	{
		perror("inet_pton");
		close(socket_fd);
		return -1;
	}

	uint16_t id = (uint16_t)getpid();

	for (int i = 0; i < MAX_HOPS; i++)
	{
		out->hops[i].number = i + 1;
		for (int j = 0; j < PROBE_QTY; j++)
		{
			out->hops[i].rtt[j] = NAN;
		}
	}

	out->hop_count = MAX_HOPS;
	for (int ttl = 1; ttl <= MAX_HOPS; ttl++)
	{
		bool reachedDest = false;
		bool sawRouter = false;
		for (int probe = 0; probe < PROBE_QTY; probe++)
		{
			struct probe_stats outP;
			int seq = (ttl - 1) * PROBE_QTY + probe + 1;
			if (kittyProbe(socket_fd, &addr, id, seq, &outP, ttl) == -1)
			{
				fprintf(stderr, "Something Went Wrong... TwT\n");
				close(socket_fd);
				return -1;
			}
			else
			{
				if (outP.kind != PROBE_NOREPLY)
				{
					out->hops[ttl - 1].rtt[probe] = outP.rtt;
					snprintf(out->hops[ttl - 1].hop_addrs[probe], sizeof(out->hops[ttl - 1].hop_addrs[probe]), "%s", outP.recvAddr);
					if (outP.kind == PROBE_ECHOREPLY || outP.kind == PROBE_UNREACHABLE)
					{
						reachedDest = true;
					}
					else
					{
						sawRouter = true;
					}
				}
			}
		}
		
		if(reachedDest){
			out->hops[ttl - 1].status = HOP_DESTINATION;
			out->hop_count = ttl;
			break;
		
		} else if(sawRouter) {
			out->hops[ttl - 1].status = HOP_ROUTER;
		} else {
			out->hops[ttl - 1].status = HOP_NOREPLY;
		}
	}

	



	close(socket_fd);
	return 0;
}