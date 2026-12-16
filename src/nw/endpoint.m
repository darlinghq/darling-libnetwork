/*
 This file is part of Darling.

 Copyright (C) 2020 Lubos Dolezel

 Darling is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 Darling is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with Darling.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <nw/internal/endpoint.h>
#include <nw/internal/stubs.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

extern int darling_nw_parse_numeric_port(const char *port);

extern void NimMain(void);

static pthread_once_t darlingNimOnce = PTHREAD_ONCE_INIT;

static void darling_initialize_nim(void) {
	NimMain();
}

@implementation _NW_CONCRETE_IMPL(nw_endpoint)

DARLING_NW_CLASS_STUB;

- (void)dealloc {
	free(hostname);
	free(port_string);
	[super dealloc];
}

@end

DARLING_NW_STUB(nw_endpoint_address_endpoint_matches_address);
DARLING_NW_STUB(nw_endpoint_copy_association);
DARLING_NW_STUB(nw_endpoint_copy_custom_data);
DARLING_NW_STUB(nw_endpoint_copy_custom_resolver_block);
DARLING_NW_STUB(nw_endpoint_copy_dictionary);
DARLING_NW_STUB(nw_endpoint_copy_host_port_endpoint_for_url);
DARLING_NW_STUB_FUNCTION(nw_interface_t NW_NULLABLE, nw_endpoint_copy_interface, (nw_endpoint_t NW_NON_NULL endpoint));
DARLING_NW_STUB(nw_endpoint_copy_original_endpoint);
DARLING_NW_STUB(nw_endpoint_copy_parent_endpoint);
DARLING_NW_STUB(nw_endpoint_copy_proxy_original_endpoint);
DARLING_NW_STUB(nw_endpoint_copy_txt_record_object);
DARLING_NW_STUB(nw_endpoint_create_address_with_ethernet);
DARLING_NW_STUB(nw_endpoint_create_address_with_port);
DARLING_NW_STUB_FUNCTION(nw_endpoint_t NW_NULLABLE, nw_endpoint_create_bonjour_service, (const char * NW_NON_NULL name, const char * NW_NON_NULL type, const char * NW_NON_NULL domain));
DARLING_NW_STUB(nw_endpoint_create_custom);
DARLING_NW_STUB(nw_endpoint_create_from_dictionary);
DARLING_NW_STUB(nw_endpoint_create_host_with_numeric_port);
DARLING_NW_STUB(nw_endpoint_create_srv);
DARLING_NW_STUB_FUNCTION(nw_endpoint_t NW_NULLABLE, nw_endpoint_create_unix, (const char * NW_NON_NULL path));
DARLING_NW_STUB(nw_endpoint_create_url);
DARLING_NW_STUB(nw_endpoint_create_with_peer_name);
DARLING_NW_STUB(nw_endpoint_create_with_sock_name);
DARLING_NW_STUB(nw_endpoint_get_address_family);
DARLING_NW_STUB(nw_endpoint_get_alternate_port);
DARLING_NW_STUB(nw_endpoint_get_bonjour_fullname);
DARLING_NW_STUB_FUNCTION(const char * NW_NULLABLE, nw_endpoint_get_bonjour_service_domain, (nw_endpoint_t NW_NON_NULL endpoint));
DARLING_NW_STUB_FUNCTION(const char * NW_NULLABLE, nw_endpoint_get_bonjour_service_name, (nw_endpoint_t NW_NON_NULL endpoint));
DARLING_NW_STUB_FUNCTION(const char * NW_NULLABLE, nw_endpoint_get_bonjour_service_type, (nw_endpoint_t NW_NON_NULL endpoint));
DARLING_NW_STUB(nw_endpoint_get_custom_data_length);
DARLING_NW_STUB(nw_endpoint_get_description);
DARLING_NW_STUB(nw_endpoint_get_domain_for_policy);
DARLING_NW_STUB(nw_endpoint_get_ethernet_address);
DARLING_NW_STUB(nw_endpoint_get_hash);
DARLING_NW_STUB(nw_endpoint_get_logging_description);
DARLING_NW_STUB(nw_endpoint_get_parent_endpoint_domain);
DARLING_NW_STUB(nw_endpoint_get_priority);
DARLING_NW_STUB(nw_endpoint_get_sanitized_url);
DARLING_NW_STUB(nw_endpoint_get_srv_name);
DARLING_NW_STUB(nw_endpoint_get_url);
DARLING_NW_STUB(nw_endpoint_get_url_hash);
DARLING_NW_STUB(nw_endpoint_get_url_path);
DARLING_NW_STUB(nw_endpoint_get_url_scheme);
DARLING_NW_STUB(nw_endpoint_get_weight);
DARLING_NW_STUB(nw_endpoint_is_broadcast);
DARLING_NW_STUB(nw_endpoint_is_custom_type);
DARLING_NW_STUB(nw_endpoint_is_equal);
DARLING_NW_STUB(nw_endpoint_set_alternate_port);
DARLING_NW_STUB_VOID_FUNCTION(nw_endpoint_set_interface, (nw_endpoint_t NW_NON_NULL endpoint, nw_interface_t NW_NULLABLE interface));
DARLING_NW_STUB(nw_endpoint_set_priority);
DARLING_NW_STUB(nw_endpoint_set_txt_record_object);
DARLING_NW_STUB(nw_endpoint_set_weight);

/**
 *
 * ~~~ fixed up stubs ~~~
 *
 */



nw_endpoint_t nw_endpoint_create_host(const char *hostname, const char *port) {
	if (hostname == NULL || hostname[0] == '\0' || port == NULL || port[0] == '\0')
		return NULL;

	pthread_once(&darlingNimOnce, darling_initialize_nim);
	int port_number = darling_nw_parse_numeric_port(port);
	if (port_number < 0) {
		size_t length = strlen(port);
		char *service_name = malloc(length + 1);
		if (service_name == NULL)
			return NULL;
		for (size_t i = 0; i <= length; ++i)
			service_name[i] = (char)tolower((unsigned char)port[i]);
		struct servent *service = getservbyname(service_name, "tcp");
		free(service_name);
		if (service == NULL)
			return NULL;
		port_number = ntohs((uint16_t)service->s_port);
	}

	char port_text[6];
	int port_length = snprintf(port_text, sizeof(port_text), "%d", port_number);
	if (port_length <= 0 || (size_t)port_length >= sizeof(port_text))
		return NULL;

	NWConcrete_nw_endpoint *endpoint = [NWConcrete_nw_endpoint new];
	if (endpoint == nil)
		return NULL;
	endpoint->hostname = strdup(hostname);
	endpoint->port_string = strdup(port_text);
	endpoint->port_number = (uint16_t)port_number;
	if (endpoint->hostname == NULL || endpoint->port_string == NULL) {
		[endpoint release];
		return NULL;
	}

	struct in_addr address4;
	if (inet_pton(AF_INET, hostname, &address4) == 1) {
		struct sockaddr_in *address = (struct sockaddr_in *)&endpoint->address;
		memset(address, 0, sizeof(*address));
		address->sin_len = sizeof(*address);
		address->sin_family = AF_INET;
		address->sin_port = htons((uint16_t)port_number);
		address->sin_addr = address4;
		endpoint->type = nw_endpoint_type_address;
	} else {
		struct in6_addr address6;
		if (inet_pton(AF_INET6, hostname, &address6) == 1) {
			struct sockaddr_in6 *address = (struct sockaddr_in6 *)&endpoint->address;
			memset(address, 0, sizeof(*address));
			address->sin6_len = sizeof(*address);
			address->sin6_family = AF_INET6;
			address->sin6_port = htons((uint16_t)port_number);
			address->sin6_addr = address6;
			endpoint->type = nw_endpoint_type_address;
		} else {
			endpoint->type = nw_endpoint_type_host;
		}
	}
	return (nw_endpoint_t)endpoint;
}

nw_endpoint_t nw_endpoint_create_address(const struct sockaddr *address) {
	if (address == NULL)
		return NULL;
	NWConcrete_nw_endpoint *endpoint = [NWConcrete_nw_endpoint new];
	if (endpoint == nil)
		return NULL;
	endpoint->type = nw_endpoint_type_address;
	size_t length = address->sa_len;
	if (length > sizeof(endpoint->address))
		length = sizeof(endpoint->address);
	memcpy(&endpoint->address, address, length);

	char host_text[INET6_ADDRSTRLEN];
	uint16_t port_number = 0;
	const void *source = NULL;
	int family = endpoint->address.ss_family;
	if (family == AF_INET) {
		const struct sockaddr_in *address4 = (const struct sockaddr_in *)&endpoint->address;
		source = &address4->sin_addr;
		port_number = ntohs(address4->sin_port);
	} else if (family == AF_INET6) {
		const struct sockaddr_in6 *address6 = (const struct sockaddr_in6 *)&endpoint->address;
		source = &address6->sin6_addr;
		port_number = ntohs(address6->sin6_port);
	}
	endpoint->port_number = port_number;
	if (source != NULL && inet_ntop(family, source, host_text, sizeof(host_text)) != NULL) {
		char port_text[6];
		int port_length = snprintf(port_text, sizeof(port_text), "%u", (unsigned)port_number);
		endpoint->hostname = strdup(host_text);
		if (port_length <= 0 || (size_t)port_length >= sizeof(port_text)) {
			[endpoint release];
			return NULL;
		}
		endpoint->port_string = strdup(port_text);
		if (endpoint->hostname == NULL || endpoint->port_string == NULL) {
			[endpoint release];
			return NULL;
		}
	}
	return (nw_endpoint_t)endpoint;
}

nw_endpoint_type_t nw_endpoint_get_type(nw_endpoint_t endpoint) {
	return ((NWConcrete_nw_endpoint *)endpoint)->type;
}

const char *nw_endpoint_get_hostname(nw_endpoint_t endpoint) {
	return ((NWConcrete_nw_endpoint *)endpoint)->hostname;
}

char *nw_endpoint_copy_port_string(nw_endpoint_t endpoint) {
	NWConcrete_nw_endpoint *e = (NWConcrete_nw_endpoint *)endpoint;
	if (e->type != nw_endpoint_type_host && e->type != nw_endpoint_type_address)
		return NULL;
	return e->port_string != NULL ? strdup(e->port_string) : NULL;
}

// The name of the tracker an endpoint's host is known as, from the system's
// list of known trackers. Darling has no such list, so no endpoint is a known
// tracker and the answer is always NULL.
const char *nw_endpoint_get_known_tracker_name(nw_endpoint_t endpoint) {
	(void)endpoint;
	return NULL;
}

const struct sockaddr *nw_endpoint_get_address(nw_endpoint_t endpoint) {
	NWConcrete_nw_endpoint *e = (NWConcrete_nw_endpoint *)endpoint;
	return e->type == nw_endpoint_type_address ? (const struct sockaddr *)&e->address : NULL;
}

char *nw_endpoint_copy_address_string(nw_endpoint_t endpoint) {
	NWConcrete_nw_endpoint *e = (NWConcrete_nw_endpoint *)endpoint;
	if (e->type != nw_endpoint_type_address)
		return NULL;
	char text[INET6_ADDRSTRLEN] = "";
	if (e->address.ss_family == AF_INET)
		inet_ntop(AF_INET, &((struct sockaddr_in *)&e->address)->sin_addr, text, sizeof(text));
	else if (e->address.ss_family == AF_INET6)
		inet_ntop(AF_INET6, &((struct sockaddr_in6 *)&e->address)->sin6_addr, text, sizeof(text));
	else
		return NULL;
	return strdup(text);
}

// A numeric port string, or a service name (looked up for TCP).
uint16_t nw_endpoint_get_port(nw_endpoint_t endpoint) {
	NWConcrete_nw_endpoint *e = (NWConcrete_nw_endpoint *)endpoint;
	return e->port_number;
}
