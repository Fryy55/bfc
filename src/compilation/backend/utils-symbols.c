#include <stdint.h>
#include <stddef.h>


uint8_t const embeddedUtils[] = {
	#embed "../../../utils-object-dump/bfc-utils.o"
};

size_t const embeddedUtilsSize = sizeof(embeddedUtils);
static_assert(0 != sizeof(embeddedUtils), "embeddedUtils has the size of 0");



uint8_t const embeddedHashtag[] = {
	#embed "../../../utils-object-dump/bfc-ext-hashtag.o"
};

size_t const embeddedHashtagSize = sizeof(embeddedHashtag);
static_assert(0 != sizeof(embeddedHashtag), "embeddedHashtag has the size of 0");


uint8_t const embeddedHashtagStub[] = {
	#embed "../../../utils-object-dump/bfc-ext-hashtag-stub.o"
};

size_t const embeddedHashtagStubSize = sizeof(embeddedHashtagStub);
static_assert(0 != sizeof(embeddedHashtagStub), "embeddedHashtagStub has the size of 0");