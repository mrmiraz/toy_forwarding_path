
#include "router.h"

enum fwd_result fwd_one(struct packet *pkt, struct interface *ingress, struct forwarding_stats *stats){
    struct eth_header *eth;
    struct ipv4_header *ip;

    struct route *route;
    struct interface *egress;

    uint32_t next_hop_ip;
    uint8_t next_hop_mac[MAC_LEN];

    size_t packet_bytes;

    if (pkt == NULL || ingress == NULL || stats == NULL)
        return FWD_DROPPED;

    stats->rx_packets++;

    //1. Ethernet validation
    eth = ethernet_parse(pkt);

    if (eth == NULL ||
        eth->ether_type != ETHERTYPE_IPV4)
        goto bad_header;

    //2. IPv4 validation
    ip = ipv4_parse(pkt, eth);

    if (ip == NULL || !ipv4_validate_header(pkt, ip))
        goto bad_header;

    //3. Checksum validation
    if (!ipv4_checksum_valid(ip))
        goto bad_checksum;

    //4. TTL validation
    if (ip->ttl <= 1)
        goto ttl_expired;

    //5. Routing lookup
    route = lpm_lookup(ip->destination);

    if (route == NULL)
        goto no_route;

    egress = route->interface;

    if (egress == NULL ||
        !interface_is_up(egress))
        goto link_down;

    //6. Determine next hop
    next_hop_ip = route->has_gateway ? route->gateway : ip->destination;

    //7. ARP lookup
    if (!arp_lookup(egress, next_hop_ip, next_hop_mac))
        goto no_arp;
    
    packet_bytes = pkt->length;

    //8. Packet mutation
    ip->ttl--;
    ipv4_recalculate_checksum(ip);

    ethernet_set_destination(eth, next_hop_mac);

    ethernet_set_source(eth, egress->mac);

    // 9. NIC transmission
    if (!nic_tx_submit(egress, pkt)) {
        return FWD_TX_REJECTED;
    }

    //Do not access pkt after successful TX.
    stats->tx_packets++;
    stats->tx_bytes += packet_bytes;

    return FWD_TX_SUCCESS;

    bad_header:
        record_drop(stats, DROP_BAD_HDR);
        goto release_packet;

    bad_checksum:
        record_drop(stats, DROP_BAD_CSUM);
        goto release_packet;

    ttl_expired:
        record_drop(stats, DROP_TTL);
        goto release_packet;

    no_route:
        record_drop(stats, DROP_NO_ROUTE);
        goto release_packet;

    link_down:
        record_drop(stats, DROP_LINK_DOWN);
        goto release_packet;

    no_arp:
        record_drop(stats, DROP_NO_ARP);

    release_packet:
        packet_free(pkt);
        return FWD_DROPPED;
}
