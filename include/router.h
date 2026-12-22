
#ifndef ROUTER_H
#define ROUTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAC_LEN 6
#define MAX_ROUTES 32
#define MAX_ARP_ENTRIES 32
#define ETHERTYPE_IPV4 0x0800

enum fwd_result {
    FWD_TX_SUCCESS,
    FWD_DROPPED,
    FWD_TX_REJECTED
};

enum drop_reason {
    DROP_BAD_HDR = 1,
    DROP_BAD_CSUM,
    DROP_TTL,
    DROP_NO_ROUTE,
    DROP_LINK_DOWN,
    DROP_NO_ARP
};

struct eth_header {
    uint8_t destination[MAC_LEN];
    uint8_t source[MAC_LEN];
    uint16_t ether_type;
};

struct ipv4_header {
    uint8_t version;
    uint8_t ihl;
    uint16_t total_length;

    uint16_t identification;
    uint16_t flags_fragment;
    
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;

    uint32_t source;
    uint32_t destination;
};

struct packet {
    struct eth_header eth;
    struct ipv4_header ip;

    size_t length;
    uint8_t payload[1500];
};

struct interface {
    char name[16];
    uint8_t mac[MAC_LEN];
    bool is_up;
};

struct route {
    uint32_t network;
    uint8_t prefix_length;

    bool has_gateway;
    uint32_t gateway;

    struct interface *interface;
};

struct arp_entry {
    struct interface *interface;
    uint32_t ip;
    uint8_t mac[MAC_LEN];
};

struct forwarding_stats {
    uint64_t rx_packets;
    uint64_t tx_packets;
    uint64_t tx_bytes;
    uint64_t dropped[7];
};

/* Ethernet */

struct eth_header *ethernet_parse(struct packet *pkt);

void ethernet_set_destination(
    struct eth_header *eth,
    const uint8_t mac[MAC_LEN]);

void ethernet_set_source(
    struct eth_header *eth,
    const uint8_t mac[MAC_LEN]);

/* IPv4 */

struct ipv4_header *ipv4_parse(
    struct packet *pkt,
    const struct eth_header *eth);

bool ipv4_validate_header(
    const struct packet *pkt,
    const struct ipv4_header *ip);

bool ipv4_checksum_valid(const struct ipv4_header *ip);

void ipv4_recalculate_checksum(struct ipv4_header *ip);

/* Routing */

struct route *lpm_lookup(uint32_t destination);

bool interface_is_up(const struct interface *interface);

/* ARP */

bool arp_lookup(
    const struct interface *interface,
    uint32_t ip,
    uint8_t mac_out[MAC_LEN]);

/* Packet */

void packet_free(struct packet *pkt);

/* NIC */

bool nic_tx_submit(
    struct interface *egress,
    struct packet *pkt);

/* Statistics */

void record_drop(
    struct forwarding_stats *stats,
    enum drop_reason reason);

void print_stats(const struct forwarding_stats *stats);

/* Forwarding */

enum fwd_result fwd_one(
    struct packet *pkt,
    struct interface *ingress,
    struct forwarding_stats *stats);

/* Router initialization */

void router_init(void);

struct packet *packet_create_demo(void);

#endif
