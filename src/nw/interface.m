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

#include <nw/internal/interface.h>
#include <nw/internal/stubs.h>

#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// Darling reports the interface types the guest's kernel makes visible: a
// loopback link, a Wi-Fi link when the kernel exposes a wireless attribute for
// it, a cellular link for the modem interfaces, and a wired link otherwise. The
// radio standard of a Wi-Fi or cellular link is not exposed through the generic
// interface attributes, so the radio type stays unknown.
static nw_interface_type_t nw_interface_type_for_name(const char* name) {
	if (strncmp(name, "lo", 2) == 0)
		return nw_interface_type_loopback;
	if (strncmp(name, "wwan", 4) == 0)
		return nw_interface_type_cellular;

#if defined(__linux__)
	char path[256];
	snprintf(path, sizeof(path), "/sys/class/net/%s/wireless", name);
	if (access(path, F_OK) == 0)
		return nw_interface_type_wifi;
#endif

	return nw_interface_type_wired;
}

@implementation _NW_CONCRETE_IMPL(nw_interface)

DARLING_NW_CLASS_STUB;

@end

DARLING_NW_STUB(nw_interface_copy_delegate_interface);
DARLING_NW_STUB(nw_interface_copy_dictionary);
DARLING_NW_STUB(nw_interface_copy_ipv4_broadcast_endpoint);
DARLING_NW_STUB(nw_interface_copy_ipv4_netmask_endpoint);
DARLING_NW_STUB(nw_interface_create_from_dictionary);
DARLING_NW_STUB(nw_interface_create_from_necp);
DARLING_NW_STUB(nw_interface_create_static);
DARLING_NW_STUB(nw_interface_create_with_index_and_name);
DARLING_NW_STUB(nw_interface_deep_compare);
DARLING_NW_STUB(nw_interface_functional_type_to_interface_subtype);
DARLING_NW_STUB(nw_interface_functional_type_to_interface_type);
DARLING_NW_STUB(nw_interface_get_active_state);
DARLING_NW_STUB(nw_interface_get_generation);
DARLING_NW_STUB(nw_interface_get_ipv4_broadcast);
DARLING_NW_STUB(nw_interface_get_ipv4_netmask);
DARLING_NW_STUB(nw_interface_get_ipv4_network_signature);
DARLING_NW_STUB(nw_interface_get_ipv6_network_signature);
DARLING_NW_STUB(nw_interface_get_mtu);
DARLING_NW_STUB(nw_interface_get_shallow_hash);
DARLING_NW_STUB(nw_interface_get_subtype);
DARLING_NW_STUB(nw_interface_is_constrained);
DARLING_NW_STUB(nw_interface_is_expensive);
DARLING_NW_STUB(nw_interface_is_multilayer_packet_logging_enabled);
DARLING_NW_STUB(nw_interface_query_lqm);
DARLING_NW_STUB(nw_interface_set_active);
DARLING_NW_STUB(nw_interface_shallow_compare);
DARLING_NW_STUB(nw_interface_subtype_get_description);
DARLING_NW_STUB(nw_interface_supports_ack_priority);
DARLING_NW_STUB(nw_interface_supports_carrier_aggregation);
DARLING_NW_STUB(nw_interface_supports_tx_start);
DARLING_NW_STUB(nw_interface_type_get_description);
DARLING_NW_STUB(nw_interface_type_to_functional_type);

static nw_interface_t nw_interface_create(const char* name, uint32_t index) {
	if (!name || name[0] == '\0' || index == 0)
		return NULL;

	_NW_CONCRETE_IMPL(nw_interface)* interface = [_NW_CONCRETE_IMPL(nw_interface) new];
	// if_indextoname() needs a buffer of at least IF_NAMESIZE; _name is IFNAMSIZ
	if (strlen(name) >= IFNAMSIZ) {
		[interface release];
		return NULL;
	}
	strcpy(interface->_name, name);
	interface->_index = index;
	interface->_type = nw_interface_type_for_name(interface->_name);
	interface->_radio_type = nw_interface_radio_type_unknown;
	return interface;
}

nw_interface_t nw_interface_create_with_name(const char* interface_name) {
	// if_nametoindex() would dereference a NULL name; the system framework
	// answers NULL for one, so check before converting the name to an index.
	if (!interface_name)
		return NULL;
	return nw_interface_create(interface_name, if_nametoindex(interface_name));
}

nw_interface_t nw_interface_create_with_index(uint32_t index) {
	char name[IF_NAMESIZE];

	if (!if_indextoname(index, name))
		return NULL;
	return nw_interface_create(name, index);
}

const char* nw_interface_get_name(nw_interface_t interface) {
	return interface ? ((_NW_CONCRETE_IMPL(nw_interface)*)interface)->_name : NULL;
}

nw_interface_type_t nw_interface_get_type(nw_interface_t interface) {
	return interface ? ((_NW_CONCRETE_IMPL(nw_interface)*)interface)->_type : nw_interface_type_other;
}

uint32_t nw_interface_get_index(nw_interface_t interface) {
	return interface ? ((_NW_CONCRETE_IMPL(nw_interface)*)interface)->_index : 0;
}

nw_interface_radio_type_t nw_interface_get_radio_type(nw_interface_t interface) {
	return interface ? ((_NW_CONCRETE_IMPL(nw_interface)*)interface)->_radio_type : nw_interface_radio_type_unknown;
}
