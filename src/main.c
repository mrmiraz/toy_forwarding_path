
#include "router.h"
#include <stdio.h>

extern struct interface lan0;

int main(void)
{
    struct forwarding_stats stats = {0};

    struct interface ingress = {
        .name = "input0",
        .mac = {0x02, 0x00, 0x00, 0x00, 0x00, 0x10},
        .is_up = true
    };

    struct packet *pkt;

    enum fwd_result result;

    printf("Starting IPv4 Router Simulator\n");

    //Initialize router configuration
    router_init();

    //Create sample packet
    pkt = packet_create_demo();

    if (pkt == NULL) {
        printf("Packet allocation failed\n");
        return 1;
    }

    //Execute forwarding pipeline.
    result = fwd_one(pkt, &ingress, &stats);

    switch (result) {

        case FWD_TX_SUCCESS:
            printf("\nForwarding successful!\n");
            break;

        case FWD_DROPPED:
            printf("\nPacket dropped!\n");
            break;

        case FWD_TX_REJECTED:
            printf("\nTX rejected!\n");
            packet_free(pkt);
            break;
    }

    print_stats(&stats);

    return 0;
}
