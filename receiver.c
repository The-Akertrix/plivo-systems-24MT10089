/* FEC-based receiver.
 * Delivers frames to the player as soon as they are received or recovered.
 * Keeps track of delivered frames using a bitmask/array to discard duplicates.
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdint.h>

#define MAX_FRAMES 1000000
static char sent_to_player[MAX_FRAMES] = {0};

void send_frame_if_new(int out_fd, uint32_t seq, const unsigned char *payload, struct sockaddr_in *player_addr) {
    if (seq >= MAX_FRAMES) return;
    if (!sent_to_player[seq]) {
        unsigned char out_buf[164];
        out_buf[0] = (seq >> 24) & 0xFF;
        out_buf[1] = (seq >> 16) & 0xFF;
        out_buf[2] = (seq >> 8) & 0xFF;
        out_buf[3] = seq & 0xFF;
        memcpy(out_buf + 4, payload, 160);
        sendto(out_fd, out_buf, 164, 0, (struct sockaddr *)player_addr, sizeof(*player_addr));
        sent_to_player[seq] = 1;
    }
}

int main(void) {
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47002);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof in_addr) < 0) {
        perror("bind 47002");
        return 1;
    }

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in player = {0};
    player.sin_family = AF_INET;
    player.sin_port = htons(47020);
    player.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char buf[2048];
    for (;;) {
        ssize_t n = recvfrom(in_fd, buf, sizeof buf, 0, NULL, NULL);
        if (n <= 0) continue;

        if (n >= 164) {
            uint32_t seq = ((uint32_t)buf[0] << 24) |
                           ((uint32_t)buf[1] << 16) |
                           ((uint32_t)buf[2] << 8)  |
                           ((uint32_t)buf[3]);

            // Forward the primary frame
            send_frame_if_new(out_fd, seq, buf + 4, &player);

            // Forward the FEC frame if present
            if (n >= 324) {
                if (seq > 0) {
                    send_frame_if_new(out_fd, seq - 1, buf + 164, &player);
                }
            }
        }
    }
    return 0;
}
