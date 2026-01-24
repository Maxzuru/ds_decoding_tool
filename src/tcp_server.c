#include <stdint.h>
#include <stdlib.h>
#include <errno.h>

#include <zephyr/posix/netinet/in.h>
#include <zephyr/posix/sys/socket.h>
#include <zephyr/posix/arpa/inet.h>
#include <zephyr/posix/poll.h>

#include <zephyr/net/socket.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "tcp_server.h"
#include <unistd.h>
#include "decoder.h"

#define BIND_PORT 4242

LOG_MODULE_DECLARE(MAIN);

static ssize_t recv_all(int sock, uint8_t *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = recv(sock, buf + total, len - total, 0);
        if (n > 0) { total += (size_t)n; continue; }
        if (n == 0) return 0; // early close
        if (errno == EINTR) continue; // syscall interrupted
        return -1;
    }
    return (ssize_t)total;
}

static uint8_t *read_binary(int sock, uint32_t *binary_len) {
	uint32_t package_len = 0;
	if (recv_all(sock, (uint8_t*)&package_len, sizeof(uint32_t)) != sizeof(uint32_t)) {
		LOG_ERR("coudn't read length of binary");
		return NULL;
	}

	uint32_t len_to_read = ntohl(package_len);
	LOG_INF("length to read: %u", len_to_read);

	if (len_to_read == 0 || len_to_read > 10 * 1024) {
		LOG_ERR("invalid length to read: %d", len_to_read);
		return NULL;
	}
	uint8_t *buf = (uint8_t*)malloc(len_to_read);
	if (!buf) {
		LOG_ERR("malloc error");
		return NULL;
	}
	ssize_t actual_read = recv_all(sock, buf, len_to_read);
	if (actual_read != len_to_read) {
		LOG_ERR("couldnt read full binary: %d != %d", actual_read, len_to_read);
		free(buf);
		return NULL;
	}
	*binary_len = actual_read;
	return buf;
}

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
			uint32_t binary_len = 0;
			uint8_t* binary = read_binary(client, &binary_len);
			if (!binary) {
				break;
			}

			size_t pos = 0;
			buf_reader reader = { binary, pos, binary_len };
			DS_HkRecord record;

    	for (size_t i = 0; i < 1; ++i) {
        if (!decode_record_from_stream(&reader, &record)) {
            printf("Error reading record from file\n");
            return 1;
        }

        print_record_line(i, &record);
    	}


			free(binary);
			break;
		}
		close(client);
	}
}
