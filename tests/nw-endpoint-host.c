/*
 This file is part of Darling.

 Copyright (C) 2026 Lê Đình Quốc Hưng @bobbyshop-vui

 Darling is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.
*/

#include <Network/Network.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition, message) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL: %s\n", message); \
		failures++; \
	} \
} while (0)

static void check_host(const char *host, const char *port, nw_endpoint_type_t type,
	const char *expected_port, uint16_t expected_number)
{
	nw_endpoint_t endpoint = nw_endpoint_create_host(host, port);
	CHECK(endpoint != NULL, "endpoint creation succeeds");
	if (endpoint == NULL)
		return;

	CHECK(nw_endpoint_get_type(endpoint) == type, "endpoint type matches input");
	CHECK(strcmp(nw_endpoint_get_hostname(endpoint), host) == 0, "hostname is preserved");
	CHECK(nw_endpoint_get_port(endpoint) == expected_number, "port number is normalized");
	const struct sockaddr *address = nw_endpoint_get_address(endpoint);
	CHECK((type == nw_endpoint_type_address) == (address != NULL),
		"sockaddr presence matches endpoint type");
	char *port_string = nw_endpoint_copy_port_string(endpoint);
	CHECK(port_string != NULL && strcmp(port_string, expected_port) == 0,
		"copied port string is normalized");
	free(port_string);
	char *address_string = nw_endpoint_copy_address_string(endpoint);
	CHECK((type == nw_endpoint_type_address) == (address_string != NULL),
		"address string presence matches endpoint type");
	free(address_string);
	nw_release(endpoint);
}

int main(void)
{
	check_host("Example.COM", "443", nw_endpoint_type_host, "443", 443);
	check_host("localhost", "-0", nw_endpoint_type_host, "0", 0);
	check_host("127.0.0.1", "00080", nw_endpoint_type_address, "80", 80);
	check_host("::1", "HTTPS", nw_endpoint_type_address, "443", 443);
	check_host("1.2.3.999", "80", nw_endpoint_type_host, "80", 80);

	CHECK(nw_endpoint_create_host("localhost", "65536") == NULL,
		"out-of-range numeric port is rejected");
	CHECK(nw_endpoint_create_host("", "443") == NULL, "empty hostname is rejected");
	CHECK(nw_endpoint_create_host("localhost", "") == NULL, "empty port is rejected");

	struct sockaddr_in address;
	memset(&address, 0, sizeof(address));
	address.sin_len = sizeof(address);
	address.sin_family = AF_INET;
	address.sin_port = htons(1234);
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	nw_endpoint_t endpoint = nw_endpoint_create_address((const struct sockaddr *)&address);
	CHECK(endpoint != NULL, "address endpoint creation succeeds");
	if (endpoint != NULL) {
		char *port_string = nw_endpoint_copy_port_string(endpoint);
		CHECK(strcmp(nw_endpoint_get_hostname(endpoint), "127.0.0.1") == 0,
			"address endpoint exposes numeric hostname");
		CHECK(port_string != NULL && strcmp(port_string, "1234") == 0,
			"address endpoint exposes numeric port string");
		free(port_string);
		nw_release(endpoint);
	}

	if (failures != 0)
		return 1;
	puts("ALL PASSED");
	return 0;
}
