
#include "router.h"

extern struct route routes[MAX_ROUTES];
extern size_t route_count;
#define MAX_32_BIT 0xFFFFFFFF

static uint32_t prefix_mask(uint8_t prefix){
    if (prefix == 0)
        return 0;
    if (prefix >= 32)
        return MAX_32_BIT;
    return MAX_32_BIT << (32 - prefix);
}

struct route *lpm_lookup(uint32_t destination){
    struct route *best = NULL;
    for (size_t i = 0; i < route_count; i++) {
        struct route *candidate = &routes[i];
        uint32_t mask = prefix_mask(candidate->prefix_length);
        if ((destination & mask) == (candidate->network & mask)) {
            if (best == NULL ||candidate->prefix_length > best->prefix_length) {
                best = candidate;
            }
        }
    }
    return best;
}

bool interface_is_up(const struct interface *interface){
    return interface != NULL && interface->is_up;
}
