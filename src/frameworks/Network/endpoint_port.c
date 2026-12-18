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

static struct DarlingEndpointIvars *darling_nw_endpoint_ivars(void *endpoint)
{
	if (endpoint == NULL)
		return NULL;
	return (struct DarlingEndpointIvars *)((uintptr_t)endpoint + sizeof(void *));
}

static char *darling_nw_endpoint_storage(void *endpoint)
{
	void *cls = objc_getClass("NWConcrete_nw_endpoint");
	uintptr_t base;

	if (cls == NULL || endpoint == NULL)
		return NULL;
	base = (uintptr_t)endpoint + class_getInstanceSize(cls);
	return (char *)base;
}

static void *darling_nw_endpoint_create(size_t extraBytes)
{
	void *cls = objc_getClass("NWConcrete_nw_endpoint");

	if (cls == NULL)
		return NULL;
	return class_createInstance(cls, extraBytes);
}

/* The port as a decimal number, or -1 when the string is not one. Leading
   whitespace and one sign are accepted; a value above 65535 is not. */
static int darling_nw_parse_numeric_port(char *port)
{
	int index = 0;
	bool negative = false;
	int value = 0;

	if (port == NULL)
		return -1;
	while (port[index] == ' ' || port[index] == '\t' || port[index] == '\n' ||
	    port[index] == '\r' || port[index] == '\v' || port[index] == '\f')
		index++;
	if (port[index] == '+') {
		index++;
	} else if (port[index] == '-') {
		negative = true;
		index++;
	}
	if (port[index] < '0' || port[index] > '9')
		return -1;
	while (port[index] >= '0' && port[index] <= '9') {
		int digit = (int)port[index] - (int)'0';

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

/* The port number, numerically or by service name, or -1. Service names are
   matched case-insensitively, as getservbyname() expects them lowercased. */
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
	for (index = 0; index < (long)nameLength; index++)
		serviceName[index] = tolower((unsigned char)port[index]);
	service = (struct DarwinServent *)getservbyname(serviceName, "tcp");
	if (service == NULL)
		return -1;
	return (int)ntohs((uint16_t)service->s_port);
}

/* The decimal port, NUL-terminated, written into destination; the number of
   characters written, or 0 when there is none. */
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
	ivars->portString = (char *)((uintptr_t)storage + (uintptr_t)(hostnameLength + 1));
	memcpy(ivars->portString, &portText[0], (size_t)portLength + 1);

	/* A numeric hostname fills in the address as well. */
	address4 = (struct DarwinSockaddrIn *)&ivars->address;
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
	if (copyLength > (long long)sizeof(ivars->address))
		copyLength = (long long)sizeof(ivars->address);
	if (copyLength > 0)
		memcpy(&ivars->address, address, (size_t)copyLength);

	address4 = (struct DarwinSockaddrIn *)&ivars->address;
	address6 = (struct DarwinSockaddrIn6 *)&ivars->address;
	family = (int)source->sa_family;
	if (copyLength > 0)
		family = (int)((struct DarwinSockaddr *)&ivars->address)->sa_family;
	if (family == AF_INET)
		ivars->portNumber = ntohs(address4->sin_port);
	else if (family == AF_INET6)
		ivars->portNumber = ntohs(address6->sin6_port);
	else
		ivars->portNumber = 0;

	if (family == AF_INET || family == AF_INET6) {
		/* The printable port sits after the 46-byte hostname region. */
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

int nw_endpoint_get_type(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL)
		return 0;
	return ivars->endpointType;
}

char *nw_endpoint_get_hostname(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL)
		return NULL;
	return ivars->hostname;
}

char *nw_endpoint_copy_port_string(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL || (ivars->endpointType != 1 && ivars->endpointType != 2) ||
	    ivars->portString == NULL)
		return NULL;
	return strdup(ivars->portString);
}

char *nw_endpoint_get_known_tracker_name(void *endpoint)
{
	(void)endpoint;
	return NULL;
}

void *nw_endpoint_get_address(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL || ivars->endpointType != 1)
		return NULL;
	return &ivars->address;
}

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
	return strdup(&text[0]);
}

uint16_t nw_endpoint_get_port(void *endpoint)
{
	struct DarlingEndpointIvars *ivars = darling_nw_endpoint_ivars(endpoint);

	if (ivars == NULL)
		return 0;
	return ivars->portNumber;
}
