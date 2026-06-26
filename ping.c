#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>

#define PING_PORT 5813

typedef struct icmp_header {
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    uint16_t id;
    uint16_t sequence;
} ICMP_HEADER;

int main() {
    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PING_PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    int socket_fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);

    ICMP_HEADER* icmp = (ICMP_HEADER*)malloc(sizeof(ICMP_HEADER));

    icmp->type = 8;
    icmp->code = 0;



    return 0;
}
