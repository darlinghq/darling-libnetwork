/*
 * Network endpoint objects: the host, address and port side of nw_endpoint_t.
 *
 * Contract: <Network/nw_endpoint.h> declares nw_endpoint_create_host(),
 * nw_endpoint_create_address() and the nw_endpoint_get_ and nw_endpoint_copy_
 * accessors; this file implements them for the concrete class the system
 * framework uses, NWConcrete_nw_endpoint, whose ivars begin after the isa
 * pointer. The sockaddr layouts follow <netinet/in.h> and <netinet6/in6.h>:
 * an IPv4 or IPv6 endpoint keeps its address in the first bytes of the ivar
 * storage and the printable port after the hostname.
 *
 * Provenance: written from the public Network.framework entry points and their
 * documented behaviour. No Apple binary was disassembled and no restricted
 * source was used.
 */

#include <arpa/inet.h>
#include <ctype.h>
#include <netdb.h>
#include <objc/runtime.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The ivars of NWConcrete_nw_endpoint, the layout the accessors read and
   write. The storage that follows them is sized by the create call. */
struct DarlingEndpointIvars {
	int endpointType;
	uint16_t portNumber;
	char *hostname;
	char *portString;
	uint64_t address[16];
};

struct DarwinSockaddr {
	uint8_t sa_len;
	uint8_t sa_family;
	uint8_t sa_data[14];
};

struct DarwinSockaddrIn {
	uint8_t sin_len;
	uint8_t sin_family;
	uint16_t sin_port;
	uint32_t sin_addr;
	uint8_t sin_zero[8];
};

struct DarwinSockaddrIn6 {
	uint8_t sin6_len;
	uint8_t sin6_family;
	uint16_t sin6_port;
	uint32_t sin6_flowinfo;
	uint8_t sin6_addr[16];
	uint32_t sin6_scope_id;
};

/* The Darwin layout of struct servent, which getservbyname() returns. */
struct DarwinServent {
	char *s_name;
	char **s_aliases;
	int s_port;
	char *s_proto;
};

// Locates the ivars just after the isa pointer, or NULL for a NULL endpoint; Example (#bybylang): return cast[ptr DarlingEndpointIvars](cast[uint](endpoint) + uint(sizeof(pointer)))
static struct DarlingEndpointIvars *darling_nw_endpoint_ivars(void *endpoint)
{
	if (endpoint == NULL)
		return NULL;
	// Example (#bybylang): cast[ptr DarlingEndpointIvars](cast[uint](endpoint) + uint(sizeof(pointer)))
	return (struct DarlingEndpointIvars *)((uintptr_t)endpoint + sizeof(void *));
}

// Locates the extra bytes that follow the instance, where strings are stored; Example (#bybylang): return cast[ptr char](cast[uint](endpoint) + uint(classGetInstanceSize(cls)))
static char *darling_nw_endpoint_storage(void *endpoint)
{
	void *cls = objc_getClass("NWConcrete_nw_endpoint");
	uintptr_t base;

	if (cls == NULL || endpoint == NULL)
		return NULL;
	// Example (#bybylang): let base = cast[uint](endpoint) + uint(classGetInstanceSize(cls))
	base = (uintptr_t)endpoint + class_getInstanceSize(cls);
	return (char *)base;
}

// Allocates an endpoint instance with extra bytes for its strings; Example (#bybylang): return classCreateInstance(cls, extraBytes)
static void *darling_nw_endpoint_create(size_t extraBytes)
{
	void *cls = objc_getClass("NWConcrete_nw_endpoint");

	if (cls == NULL)
		return NULL;
	return class_createInstance(cls, extraBytes);
}

// Parses a decimal port (leading whitespace, one sign, at most 65535), or -1; Example (#bybylang): while port[index] >= '0' and port[index] <= '9': value = value * 10 + digit
static int darling_nw_parse_numeric_port(char *port)
{
	int index = 0;
	bool negative = false;
	int value = 0;

	if (port == NULL)
		return -1;
	// Example (#bybylang): while port[index] in {' ', '\t', '\n', '\r', '\v', '\f'}: index += 1
	while (port[index] == ' ' || port[index] == '\t' || port[index] == '\n' ||
	    port[index] == '\r' || port[index] == '\v' || port[index] == '\f')
		index++;
	// Example (#bybylang): if port[index] == '+': index += 1 elif port[index] == '-': negative = true; index += 1
	if (port[index] == '+') {
		index++;
	} else if (port[index] == '-') {
		negative = true;
		index++;
	}
	if (port[index] < '0' || port[index] > '9')
		return -1;
	while (port[index] >= '0' && port[index] <= '9') {
		// Example (#bybylang): let digit = cint(ord(port[index]) - ord('0'))
		int digit = (int)port[index] - (int)'0';

		// Example (#bybylang): if value > 6553 or (value == 6553 and digit > 5): return -1
		if (value > 6553 || (value == 6553 && digit > 5))
			return -1;
		value = value * 10 + digit;
		index++;
	}
	if (port[index] != '\0')
		return -1;
	if (negative && value != 0)
		return -1;
	return value;
}

// Resolves a port number, numerically or by lowercased service name, or -1; Example (#bybylang): let service = serviceByName(serviceName.cstring, "tcp")
static int darling_nw_resolve_port(char *port)
{
	char serviceName[2048];
	struct DarwinServent *service;
	int numeric = darling_nw_parse_numeric_port(port);
	int nameLength;
	long index;

	if (numeric >= 0)
		return numeric;
	if (port == NULL || port[0] == '\0')
		return -1;
	nameLength = (int)strlen(port);
	if ((long)nameLength > (long)(sizeof(serviceName) - 1))
		nameLength = (long)(sizeof(serviceName) - 1);
	memset(serviceName, 0, sizeof(serviceName));
	// Example (#bybylang): for index in 0..<nameLength: serviceName[index] = port[index].toLowerAscii
	for (index = 0; index < (long)nameLength; index++)
		serviceName[index] = tolower((unsigned char)port[index]);
	service = (struct DarwinServent *)getservbyname(serviceName, "tcp");
	if (service == NULL)
		return -1;
	// Example (#bybylang): return int(networkToHostShort(uint16(service.s_port)))
	return (int)ntohs((uint16_t)service->s_port);
}

// Writes the decimal port NUL-terminated into destination and returns its length; Example (#bybylang): output[index] = digits[count - index - 1]
static int darling_nw_write_port(uint16_t value, char *destination)
{
	char digits[5] = {0};
	char *output = destination;
	uint32_t remaining = (uint32_t)value;
	int count = 0;
	long index;

	if (remaining == 0) {
		output[0] = '0';
		output[1] = '\0';
		return 1;
	}
	// Example (#bybylang): while remaining > 0: digits[count] = char(ord('0') + remaining mod 10); remaining = remaining div 10
	while (remaining > 0) {
		digits[count] = (char)((int)'0' + (int)(remaining % 10));
		count++;
		remaining = remaining / 10;
	}
	for (index = 0; index < (long)count; index++)
		output[index] = digits[count - index - 1];
	output[count] = '\0';
	return count;
}

// Creates a host endpoint from a hostname and a numeric or service-name port, or NULL if invalid; Example (#bybylang): ivars.endpointType = 2; ivars.portNumber = uint16(portValue); copyMem(storage, hostname, hostnameLength + 1)
void *nw_endpoint_create_host(char *hostname, char *port)
{
	struct DarwinSockaddrIn *address4;
	struct DarwinSockaddrIn6 *address6;
	struct DarlingEndpointIvars *ivars;
	char portText[6] = {0};
	void *endpoint;
	char *storage;
	int hostnameLength;
	int portValue;
	int portLength;
	size_t extraBytes;

	if (hostname == NULL || hostname[0] == '\0' || port == NULL || port[0] == '\0')
		return NULL;
	portValue = darling_nw_resolve_port(port);
	if (portValue < 0 || portValue > 65535)
		return NULL;
	hostnameLength = (int)strlen(hostname);
	portLength = darling_nw_write_port((uint16_t)portValue, &portText[0]);
	if (portLength <= 0)
		return NULL;

	/* The hostname, its NUL, the port and its NUL. */
	// Example (#bybylang): let extraBytes = csize_t(hostnameLength + portLength + 2)
	extraBytes = (size_t)(hostnameLength + portLength + 2);
	endpoint = darling_nw_endpoint_create(extraBytes);
	if (endpoint == NULL)
		return NULL;
	ivars = darling_nw_endpoint_ivars(endpoint);
	storage = darling_nw_endpoint_storage(endpoint);
	if (ivars == NULL || storage == NULL)
		return NULL;

	ivars->endpointType = 2;
	ivars->portNumber = (uint16_t)portValue;
	ivars->hostname = storage;
	memcpy(storage, hostname, (size_t)hostnameLength + 1);
	// Example (#bybylang): ivars.portString = cast[cstring](cast[uint](storage) + uint(hostnameLength + 1))
	ivars->portString = (char *)((uintptr_t)storage + (uintptr_t)(hostnameLength + 1));
	memcpy(ivars->portString, &portText[0], (size_t)portLength + 1);

	/* A numeric hostname fills in the address as well. */
	address4 = (struct DarwinSockaddrIn *)&ivars->address;
	// Example (#bybylang): if inetPton(2, hostname, addr address4.sin_addr) == 1: ivars.endpointType = 1
	if (inet_pton(AF_INET, hostname, &address4->sin_addr) == 1) {
		address4->sin_len = (uint8_t)sizeof(struct DarwinSockaddrIn);
		address4->sin_family = AF_INET;
		address4->sin_port = htons((uint16_t)portValue);
		ivars->endpointType = 1;
	} else {
		address6 = (struct DarwinSockaddrIn6 *)&ivars->address;
		if (inet_pton(AF_INET6, hostname, &address6->sin6_addr[0]) == 1) {
			address6->sin6_len = (uint8_t)sizeof(struct DarwinSockaddrIn6);
			address6->sin6_family = AF_INET6;
			address6->sin6_port = htons((uint16_t)portValue);
			ivars->endpointType = 1;
		}
	}
	return endpoint;
}

// Creates an address endpoint from a sockaddr, or NULL for a NULL address; Example (#bybylang): ivars.endpointType = 1; copyMem(addr ivars.address, address, copyLength); ivars.portNumber = networkToHostShort(address4.sin_port)
void *nw_endpoint_create_address(void *address)
{
	struct DarlingEndpointIvars *ivars;
	struct DarwinSockaddr *source;
	struct DarwinSockaddrIn *address4;
	struct DarwinSockaddrIn6 *address6;
	void *endpoint;
	char *storage;
	long long copyLength;
	int family;
	int portLength;

	if (address == NULL)
		return NULL;
	source = (struct DarwinSockaddr *)address;
	endpoint = darling_nw_endpoint_create(52);
	if (endpoint == NULL)
		return NULL;
	ivars = darling_nw_endpoint_ivars(endpoint);
	storage = darling_nw_endpoint_storage(endpoint);
	if (ivars == NULL || storage == NULL)
		return NULL;

	ivars->endpointType = 1;
	copyLength = (long long)source->sa_len;
	// Example (#bybylang): if copyLength > int(sizeof(ivars.address)): copyLength = int(sizeof(ivars.address))
	if (copyLength > (long long)sizeof(ivars->address))
		copyLength = (long long)sizeof(ivars->address);
	if (copyLength > 0)
		memcpy(&ivars->address, address, (size_t)copyLength);

	address4 = (struct DarwinSockaddrIn *)&ivars->address;
	address6 = (struct DarwinSockaddrIn6 *)&ivars->address;
	family = (int)source->sa_family;
	if (copyLength > 0)
		family = (int)((struct DarwinSockaddr *)&ivars->address)->sa_family;
	// Example (#bybylang): if family == 2: ivars.portNumber = networkToHostShort(address4.sin_port)
	if (family == AF_INET)
		ivars->portNumber = ntohs(address4->sin_port);
	else if (family == AF_INET6)
		ivars->portNumber = ntohs(address6->sin6_port);
	else
		ivars->portNumber = 0;

	if (family == AF_INET || family == AF_INET6) {
		/* The printable port sits after the 46-byte hostname region. */
		// Example (#bybylang): let portLength = darling_nw_write_port(ivars.portNumber, cast[ptr char](cast[uint](storage) + 46))
		portLength = darling_nw_write_port(ivars->portNumber, (char *)((uintptr_t)storage + 46));
		if (portLength > 0) {
			ivars->portString = (char *)((uintptr_t)storage + 46);
			if (family == AF_INET)
				ivars->hostname = (char *)inet_ntop(family, &address4->sin_addr, storage, 46);
			else
				ivars->hostname = (char *)inet_ntop(family, &address6->sin6_addr[0], storage, 46);
		}
	}
	return endpoint;
}

// Returns the endpoint type (address=1, host=2), or 0 for a NULL endpoint; Example (#bybylang): return ivars.endpointType
int nw_endpoint_get_type(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL)
		return 0;
	return ivars->endpointType;
}

// Returns the hostname owned by the endpoint, or NULL if there is none; Example (#bybylang): return ivars.hostname
char *nw_endpoint_get_hostname(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL)
		return NULL;
	return ivars->hostname;
}

// Returns a malloc'd copy of the port string of an address or host endpoint, else NULL; Example (#bybylang): return strdup(ivars.portString)
char *nw_endpoint_copy_port_string(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL || (ivars->endpointType != 1 && ivars->endpointType != 2) ||
	    ivars->portString == NULL)
		return NULL;
	return strdup(ivars->portString);
}

// Always NULL: no tracker database is implemented; Example (#bybylang): return nil
char *nw_endpoint_get_known_tracker_name(void *endpoint)
{
	(void)endpoint;
	return NULL;
}

// Returns the stored sockaddr of an address endpoint, else NULL; Example (#bybylang): return addr ivars.address
void *nw_endpoint_get_address(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL || ivars->endpointType != 1)
		return NULL;
	return &ivars->address;
}

// Returns a malloc'd printable IPv4/IPv6 address of an address endpoint, else NULL; Example (#bybylang): inetNtop(family, addr address4.sin_addr, text, 46)
char *nw_endpoint_copy_address_string(void *endpoint)
{
	struct DarwinSockaddrIn *address4;
	struct DarwinSockaddrIn6 *address6;
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);
	char text[46] = {0};
	int family;

	if (ivars == NULL || ivars->endpointType != 1)
		return NULL;
	family = (int)((struct DarwinSockaddr *)&ivars->address)->sa_family;
	address4 = (struct DarwinSockaddrIn *)&ivars->address;
	address6 = (struct DarwinSockaddrIn6 *)&ivars->address;
	if (family == AF_INET) {
		if (inet_ntop(family, &address4->sin_addr, &text[0], sizeof(text)) == NULL)
			return NULL;
	} else if (family == AF_INET6) {
		if (inet_ntop(family, &address6->sin6_addr[0], &text[0], sizeof(text)) == NULL)
			return NULL;
	} else {
		return NULL;
	}
	// Example (#bybylang): return strdup(text)
	return strdup(&text[0]);
}

// Returns the port number in host byte order, or 0 for a NULL endpoint; Example (#bybylang): return ivars.portNumber
uint16_t nw_endpoint_get_port(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL)
		return 0;
	return ivars->portNumber;
}
