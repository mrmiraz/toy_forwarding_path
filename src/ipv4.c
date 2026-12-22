
#include "router.h"

struct ipv4_header *ipv4_parse(
    struct packet *pkt,
    const struct eth_header *eth)
{
    if (pkt == NULL || eth == NULL)
        return NULL;

    if (pkt->length < sizeof(struct eth_header) + sizeof(struct ipv4_header))
        return NULL;
    return &pkt->ip;
}

bool ipv4_validate_header(
    const struct packet *pkt,
    const struct ipv4_header *ip)
{
    size_t header_length;

    if (pkt == NULL || ip == NULL)
        return false;

    if (ip->version != 4 || ip->ihl != 5)
        return false;

    header_length = (size_t)ip->ihl * 4;

    if (ip->total_length < header_length)
        return false;

    // if (pkt->length < sizeof(struct eth_header) + ip->total_length)
    //     return false;

    return true;
}

static uint16_t ipv4_compute_checksum(
    const struct ipv4_header *ip)
{
    uint32_t sum = 0;

    sum += (uint16_t)(
        ((uint16_t)ip->version << 12) |
        ((uint16_t)ip->ihl << 8)
    );

    sum += ip->total_length;
    sum += ip->identification;
    sum += ip->flags_fragment;

    sum += (uint16_t)(ip->ttl << 8 | ip->protocol);

    sum += (uint16_t)(ip->source >> 16);
    sum += (uint16_t)ip->source;

    sum += (uint16_t)(ip->destination >> 16);
    sum += (uint16_t)ip->destination;

    while (sum >> 16){
        sum = (sum & 0xFFFF) + (sum >> 16);
    }

    return (uint16_t)(~sum);
}

bool ipv4_checksum_valid(const struct ipv4_header *ip)
{
    if (ip == NULL)
        return false;

    return ip->checksum == ipv4_compute_checksum(ip);
}

void ipv4_recalculate_checksum(struct ipv4_header *ip)
{
    if (ip == NULL) return;
    ip->checksum = 0;
    ip->checksum = ipv4_compute_checksum(ip);
}
