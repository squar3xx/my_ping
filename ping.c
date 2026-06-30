#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netinet/ip_icmp.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>

#define PING_PORT 5813
#define IP_ADDRESS "8.8.8.8"

typedef struct icmp_header {
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    uint16_t id;
    uint16_t sequence;
} ICMP_HEADER;

unsigned short checksum(void* addr, int count);

int main() {
    int socket_fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (socket_fd <= 0) {
        perror("Ошибка создания сокета");
    }

    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PING_PORT);
    if (inet_pton(AF_INET, IP_ADDRESS, &(server.sin_addr.s_addr)) <= 0) {
        perror("Что-то не так с IP адресом.");
        printf("Код ошибки: %d", errno);
    }

    char payload[] = "HELLO";
    int payload_size = sizeof(payload);


    int packet_size = sizeof(ICMP_HEADER) + payload_size;
    char packet[packet_size];

    ICMP_HEADER* icmp = (ICMP_HEADER*)packet;

    icmp->type = 8;
    icmp->code = 0;
    icmp->checksum = 0;
    icmp->id = htons(1234);
    icmp->sequence = htons(1);

    memcpy(packet + sizeof(*icmp), payload, payload_size);

    icmp->checksum = checksum(packet, packet_size);

    sendto(socket_fd, packet, packet_size, 0, (struct sockaddr*)&server, sizeof(server));

    while(1) {
        struct sockaddr_in reply_addr;
        socklen_t addr_size = sizeof(reply_addr);

        char buffer[256];
        ssize_t bytes = recvfrom(socket_fd, buffer, 256, 0, (struct sockaddr*)&reply_addr, &addr_size);
        if (bytes < 0) {
            perror("Ответ не был получен.");
        }

        ICMP_HEADER* reply_icmp = (ICMP_HEADER*)(buffer + 20);

        if (reply_icmp->type == 0 && ntohs(reply_icmp->id) == 1234) {
            char* answer = buffer + 28;
            printf("%s\n", answer);

            break;
        }

    }

    return 0;
}

unsigned short checksum(void* addr, int count) {
    unsigned long sum = 0;
    unsigned short* ptr = addr;

    // Складываем 16-ти битные слова
    while (count > 1) {
        sum += *ptr++;
        count -= 2;
    }

    // Если остался 1 байт, его тоже складываем
    if (count > 0) {
        sum += *(unsigned char *)ptr;
    }

    // Пока есть старшие биты
    while (sum >> 16) {
        // Складываем получившиеся в результате битовой операции И младший биты и превратившиеся в младшие биты старшие
        sum = (sum & 0xFFFF) + (sum >> 16);
    }

    return (unsigned short)(~sum);

}
