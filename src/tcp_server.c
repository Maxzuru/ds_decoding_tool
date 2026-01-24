#include <stdlib.h>
#include <errno.h>

#include <zephyr/posix/netinet/in.h>
#include <zephyr/posix/sys/socket.h>
#include <zephyr/posix/arpa/inet.h>
#include <zephyr/posix/poll.h>

#include <zephyr/net/socket.h>
#include <zephyr/kernel.h>
#include "tcp_server.h"
#include <unistd.h>

#define BIND_PORT 4242

LOG_MODULE_DECLARE(MAIN);

int tcp_loop(void)
{
	int serv;
	struct sockaddr_in bind_addr = {
		.sin_family = AF_INET,
		.sin_addr.s_addr = htonl(INADDR_ANY),
		.sin_port = htons(BIND_PORT),
	};
	static int counter;

	serv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (serv < 0) {
		LOG_ERR("error: socket: %d", errno);
		exit(1);
	}

	if (bind(serv, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
		LOG_ERR("error: bind: %d", errno);
		exit(1);
	}

	if (listen(serv, 5) < 0) {
		LOG_ERR("error: listen: %d", errno);
		exit(1);
	}

	LOG_INF("Ready for connection on port %d...", BIND_PORT);

	while (1) {
		struct sockaddr_in client_addr;
		socklen_t client_addr_len = sizeof(client_addr);
		char addr_str[32];
		int client = accept(serv, (struct sockaddr *)&client_addr,
				    &client_addr_len);

		if (client < 0) {
			LOG_ERR("error: accept: %d", errno);
			continue;
		}

		inet_ntop(AF_INET, &client_addr.sin_addr, addr_str,
			  sizeof(addr_str));
		LOG_INF("Connection #%d from %s", counter++, addr_str);

		while (1) {
			char buf[128], *p;
			int len = recv(client, buf, sizeof(buf), 0);
			int out_len;

			if (len <= 0) {
				if (len < 0) {
					LOG_ERR("error: recv: %d", errno);
				}
				break;
			}

			p = buf;
			do {
				out_len = send(client, p, len, 0);
				if (out_len < 0) {
					LOG_ERR("error: send: %d", errno);
					goto error;
				}
				p += out_len;
				len -= out_len;
			} while (len);
		}

error:
		close(client);
		LOG_INF("Connection from %s closed", addr_str);
	}
	return 0;
}
