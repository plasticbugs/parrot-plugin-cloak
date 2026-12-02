// test/host/cvxip_host.c -- the SDK's cvxip_fast() for the kit's Mac model of
// the cart (test/run.sh), which has cvxip.h but not the function: there's
// no flash to make fast here, so it says it worked (the note shows no " x").
#include "cvxip.h"

bool cvxip_fast(void) { return true; }
