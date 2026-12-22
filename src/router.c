
#include "router.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IPV4(a,b,c,d) (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8)  | (uint32_t)(d))

struct interface lan0 = {
    .name = "lan0",
    .mac = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01},
    .is_up = true
};

struct interface wan0 = {
    .name = "wan0",
    .mac = {0x02, 0x00, 0x00, 0x00, 0x00, 0x02},
    .is_up = true
};

struct route routes[MAX_ROUTES];
size_t route_count = 0;

struct arp_entry arp_table[MAX_ARP_ENTRIES];
size_t arp_count = 0;

void router_init(void){
    route_count = 0;
    arp_count = 0;

    routes[route_count++] = (struct route) {
        .network = IPV4(10, 0, 0, 0),
        .prefix_length = 24,
        .has_gateway = false,
        .interface = &lan0
    };

    routes[route_count++] = (struct route) {
        .network = IPV4(192, 168, 1, 0),
        .prefix_length = 24,
        .has_gateway = true,
        .gateway = IPV4(192, 168, 1, 1),
        .interface = &wan0
    };

    arp_table[arp_count++] = (struct arp_entry) {
        .interface = &lan0,
        .ip = IPV4(10, 0, 0, 2),
        .mac = {0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0x02}
    };

    arp_table[arp_count++] = (struct arp_entry) {
        .interface = &wan0,
        .ip = IPV4(192, 168, 1, 1),
        .mac = {0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0x01}
    };
}

struct packet *packet_create_demo(void){
    struct packet *pkt = calloc(1, sizeof(*pkt));

    if (pkt == NULL){
        return NULL;
    }

    pkt->length = sizeof(struct eth_header) + sizeof(struct ipv4_header);
    pkt->eth.ether_type = ETHERTYPE_IPV4;

    pkt->ip.version = 4;
    pkt->ip.ihl = 5;
    pkt->ip.ttl = 64;
    pkt->ip.protocol = 17;

    pkt->ip.total_length = sizeof(struct ipv4_header);

    pkt->ip.source = IPV4(10, 0, 0, 2);
    pkt->ip.destination = IPV4(10, 0, 0, 2);

    ipv4_recalculate_checksum(&pkt->ip);
    return pkt;
}

bool nic_tx_submit(struct interface *egress, struct packet *pkt){
    if (egress == NULL || pkt == NULL)
        return false;

    if (!egress->is_up)
        return false;

    printf("NIC TX: %s accepted packet (%zu bytes)\n", egress->name, pkt->length);

    //Simulated NIC takes ownership of the packet.
    packet_free(pkt);

    return true;
}

void record_drop(struct forwarding_stats *stats, enum drop_reason reason){
    if (stats == NULL)
        return;

    if (reason >= DROP_BAD_HDR && reason <= DROP_NO_ARP)
        stats->dropped[reason]++;
}

void print_stats(const struct forwarding_stats *stats){
    if (stats == NULL)
        return;

    printf("\n========== ROUTER STATISTICS ==========\n");

    printf("RX packets: %llu\n",(unsigned long long)stats->rx_packets);

    printf("TX packets: %llu\n",(unsigned long long)stats->tx_packets);

    printf("TX bytes: %llu\n",(unsigned long long)stats->tx_bytes);

    printf("\nDrop counters:\n");

    printf("BAD HEADER : %llu\n",(unsigned long long)stats->dropped[DROP_BAD_HDR]);

    printf("BAD CSUM   : %llu\n",(unsigned long long)stats->dropped[DROP_BAD_CSUM]);

    printf("TTL        : %llu\n",(unsigned long long)stats->dropped[DROP_TTL]);

    printf("NO ROUTE   : %llu\n",(unsigned long long)stats->dropped[DROP_NO_ROUTE]);

    printf("LINK DOWN  : %llu\n",(unsigned long long)stats->dropped[DROP_LINK_DOWN]);

    printf("NO ARP     : %llu\n", (unsigned long long)stats->dropped[DROP_NO_ARP]);

    printf("=======================================\n");
}
