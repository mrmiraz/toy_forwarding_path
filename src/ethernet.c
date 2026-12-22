
#include "router.h"

#include <string.h>

struct eth_header *ethernet_parse(struct packet *pkt){
    if (pkt == NULL)
        return NULL;
    if (pkt->length < sizeof(struct eth_header))
        return NULL;
    return &pkt->eth;
}

void ethernet_set_destination(struct eth_header *eth, const uint8_t mac[MAC_LEN]){
    if (eth == NULL || mac == NULL)
        return;
    memcpy(eth->destination, mac, MAC_LEN);
}

void ethernet_set_source(struct eth_header *eth, const uint8_t mac[MAC_LEN]){
    if (eth == NULL || mac == NULL)
        return;
    memcpy(eth->source, mac, MAC_LEN);
}
