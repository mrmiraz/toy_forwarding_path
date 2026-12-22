
#include "router.h"

#include <stdlib.h>

void packet_free(struct packet *pkt)
{
    free(pkt);
}
