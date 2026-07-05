#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netinet/ip_icmp.h>
#include <unistd.h>
#include <stdlib.h>

typedef struct icmp_header {
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    uint16_t id;
    uint16_t sequence;
} ICMP_HEADER;

unsigned short checksum(void* addr, int count);

int main() {
    struct sockaddr_in *addr = NULL;
    struct sockaddr_in6 *addr6 = NULL;

    struct timeval st_time, end_time;
    long long start_us, end_us;
    double elapsed_ms;

    int ipv = 0;

    char ipaddr[40];
    scanf("%s", ipaddr);

    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = 0;

    struct sockaddr_in6 server6 = {0};
    server6.sin6_family = AF_INET6;
    server6.sin6_port = 0;

    //int socket_fd = socket(ipv, SOCK_RAW, IPPROTO_ICMP);
    int socket_fd;

    if (inet_pton(AF_INET6, ipaddr, &(server6.sin6_addr.s6_addr)) == 1) {
        ipv = AF_INET6;
        socket_fd = socket(ipv, SOCK_RAW, IPPROTO_ICMPV6);
    }
    else if (inet_pton(AF_INET, ipaddr, &(server.sin_addr.s_addr)) == 1) {
        ipv = AF_INET;
        socket_fd = socket(ipv, SOCK_RAW, IPPROTO_ICMP);
    }
    else {
        puts("Что то не так с IP адресом");
        return 0;
    }

    if (socket_fd <= 0) {
        perror("Ошибка создания сокета");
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
    icmp->sequence = htons(1); //sequnce должен меняться на 1 после каждого отправленого пакета

    memcpy(packet + sizeof(*icmp), payload, payload_size);

    icmp->checksum = checksum(packet, packet_size);

    printf("\nPING %s\n", ipaddr);

    while(1) {
        gettimeofday(&st_time, NULL);
        if (ipv == AF_INET) {
            sendto(socket_fd, packet, packet_size, 0, (struct sockaddr*)&server, sizeof(server));
        } else if (ipv == AF_INET6) {
            sendto(socket_fd, packet, packet_size, 0, (struct sockaddr*)&server6, sizeof(server6));
        }

        struct sockaddr_storage reply_addr;
        socklen_t addr_size = sizeof(reply_addr);

        char buffer[256];
        ssize_t bytes = recvfrom(socket_fd, buffer, 256, 0, (struct sockaddr*)&reply_addr, &addr_size);
        if (bytes < 0) {
            perror("Ответ не был получен.");
        }

        gettimeofday(&end_time, NULL);

        start_us = st_time.tv_sec * 1000000 + st_time.tv_usec;
        end_us = end_time.tv_sec * 1000000 + end_time.tv_usec;

        elapsed_ms = (double)(end_us - start_us) / 1000;

        ICMP_HEADER* reply_icmp = (ICMP_HEADER*)(buffer + 20);

        char reply_paddr[INET6_ADDRSTRLEN];
        if (reply_addr.ss_family == AF_INET) {
            addr = (struct sockaddr_in*)&reply_addr;
            inet_ntop(AF_INET, &(addr->sin_addr), reply_paddr, INET6_ADDRSTRLEN);
        } else if(reply_addr.ss_family == AF_INET6) {
            addr6 = (struct sockaddr_in6*)&reply_addr;
            inet_ntop(AF_INET6, &(addr6->sin6_addr), reply_paddr, INET6_ADDRSTRLEN);
        }


        //char* reply_paddr = inet_ntoa(addr.sin_addr);

        switch(reply_icmp->type) {
            case ICMP_ECHOREPLY: {
                char* answer = buffer + 28;
                printf("echo=%s | %d bytes from %s : icmp_seq=%d responce_time=%f ms\n", answer,(int)bytes, reply_paddr, ntohs(reply_icmp->sequence),elapsed_ms);
                break;
            }
            case ICMP_DEST_UNREACH:
                switch(reply_icmp->code) {
                    case ICMP_NET_UNREACH:
                        printf("%d bytes from %s : Destination Network Unreachable\n", (int)bytes, reply_paddr);
                        break;
                    case ICMP_HOST_UNREACH:
                        printf("%d bytes from %s : Destination Host Unreachable\n", (int)bytes, reply_paddr);
                        break;
                    default:
                        printf("%d bytes from %s : Destination Unreachable\n", (int)bytes, reply_paddr);
                }
        }
        sleep(2);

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
