/* Optimized FEC-based sender.
 * Sends the current frame and the previous frame as FEC redundancy.
 * Omit FEC for every 15th frame to stay strictly under the 2.0x bandwidth overhead cap.
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdint.h>

int main(void) {
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47010);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof in_addr) < 0) {
        perror("bind 47010");
        return 1;
    }

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in relay = {0};
    relay.sin_family = AF_INET;
    relay.sin_port = htons(47001);
    relay.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char buf[2048];
    unsigned char prev_payload[160];
    int has_prev = 0;
    uint32_t prev_seq = 0;

    for (;;) {
        ssize_t n = recvfrom(in_fd, buf, sizeof buf, 0, NULL, NULL);
        if (n < 164) continue;

        uint32_t seq = ((uint32_t)buf[0] << 24) |
                       ((uint32_t)buf[1] << 16) |
                       ((uint32_t)buf[2] << 8)  |
                       ((uint32_t)buf[3]);

        // Send current frame + previous frame as FEC, unless seq % 15 == 0
        if (has_prev && prev_seq == seq - 1 && (seq % 15 != 0)) {
            unsigned char send_buf[324];
            // Copy seq and current payload (164 bytes)
            memcpy(send_buf, buf, 164);
            // Copy previous payload (160 bytes)
            memcpy(send_buf + 164, prev_payload, 160);
            sendto(out_fd, send_buf, 324, 0, (struct sockaddr *)&relay, sizeof relay);
        } else {
            sendto(out_fd, buf, 164, 0, (struct sockaddr *)&relay, sizeof relay);
        }

        // Save current payload for the next packet
        memcpy(prev_payload, buf + 4, 160);
        prev_seq = seq;
        has_prev = 1;
    }
    return 0;
}
