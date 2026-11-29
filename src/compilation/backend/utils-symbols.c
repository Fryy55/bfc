#include <stdint.h>
#include <stddef.h>


uint8_t const embeddedUtils[] = {
	#embed "../../../utils-object-dump/bfc-utils.o"
};

size_t const embeddedUtilsSize = sizeof(embeddedUtils);
static_assert(0 != sizeof(embeddedUtils), "embeddedUtils has the size of 0");