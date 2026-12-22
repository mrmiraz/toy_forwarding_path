
#include "router.h"

#include <string.h>

extern struct arp_entry arp_table[MAX_ARP_ENTRIES];
extern size_t arp_count;

bool arp_lookup(const struct interface *interface, uint32_t ip, uint8_t mac_out[MAC_LEN]){
    if (interface == NULL || mac_out == NULL)
        return false;
    for (size_t i = 0; i < arp_count; i++) {
        if (arp_table[i].interface == interface && arp_table[i].ip == ip) {
            memcpy(mac_out, arp_table[i].mac, MAC_LEN);
            return true;
        }
    }
    return false;
}
