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

#ifndef _NW_INTERFACE_H_
#define _NW_INTERFACE_H_

#include <nw/base.h>
#include <stdint.h>

_NW_OPAQUE(nw_interface);

typedef _NW_ENUM(int, nw_interface_type_t) {
	nw_interface_type_other = 0,
	nw_interface_type_wifi = 1,
	nw_interface_type_cellular = 2,
	nw_interface_type_wired = 3,
	nw_interface_type_loopback = 4,
};

// The medium an interface's link uses, as in <Network/interface.h>. A wired
// interface has no radio type; nw_interface_radio_type_unknown reports that.
typedef _NW_ENUM(int, nw_interface_radio_type_t) {
	nw_interface_radio_type_unknown = 0,
	nw_interface_radio_type_wifi_b = 1,
	nw_interface_radio_type_wifi_a = 2,
	nw_interface_radio_type_wifi_g = 3,
	nw_interface_radio_type_wifi_n = 4,
	nw_interface_radio_type_wifi_ac = 5,
	nw_interface_radio_type_wifi_ax = 6,
	nw_interface_radio_type_cell_lte = 0x80,
	nw_interface_radio_type_cell_endc_sub6 = 0x81,
	nw_interface_radio_type_cell_endc_mmw = 0x82,
	nw_interface_radio_type_cell_nr_sa_sub6 = 0x83,
	nw_interface_radio_type_cell_nr_sa_mmw = 0x84,
	nw_interface_radio_type_cell_wcdma = 0x85,
	nw_interface_radio_type_cell_gsm = 0x86,
	nw_interface_radio_type_cell_cdma = 0x87,
	nw_interface_radio_type_cell_evdo = 0x88,
};

// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_interface_copy_delegate_interface(void);
void* nw_interface_copy_dictionary(void);
void* nw_interface_copy_ipv4_broadcast_endpoint(void);
void* nw_interface_copy_ipv4_netmask_endpoint(void);
void* nw_interface_create_from_dictionary(void);
void* nw_interface_create_from_necp(void);
void* nw_interface_create_static(void);
void* nw_interface_create_with_index_and_name(void);
#endif // DARLING
NW_RETURNS_RETAINED nw_interface_t NW_NULLABLE nw_interface_create_with_name(const char * NW_NON_NULL interface_name) NW_AVAILABLE_2018;
// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_interface_deep_compare(void);
void* nw_interface_functional_type_to_interface_subtype(void);
void* nw_interface_functional_type_to_interface_type(void);
void* nw_interface_get_active_state(void);
void* nw_interface_get_generation(void);
void* nw_interface_get_ipv4_broadcast(void);
void* nw_interface_get_ipv4_netmask(void);
void* nw_interface_get_ipv4_network_signature(void);
void* nw_interface_get_ipv6_network_signature(void);
void* nw_interface_get_mtu(void);
#endif // DARLING
const char * NW_NON_NULL nw_interface_get_name(nw_interface_t NW_NON_NULL interface) NW_AVAILABLE_2018;
// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_interface_get_shallow_hash(void);
void* nw_interface_get_subtype(void);
#endif // DARLING
nw_interface_type_t nw_interface_get_type(nw_interface_t NW_NON_NULL interface) NW_AVAILABLE_2018;

// The radio type of the interface's link. The Swift overlay asks for it when it
// exposes NWInterface.RadioType; an interface whose medium we cannot tell apart
// reports nw_interface_radio_type_unknown.
nw_interface_radio_type_t nw_interface_get_radio_type(nw_interface_t NW_NON_NULL interface) API_AVAILABLE(macos(12.0), ios(15.0), watchos(8.0), tvos(15.0));
// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_interface_is_constrained(void);
void* nw_interface_is_expensive(void);
void* nw_interface_is_multilayer_packet_logging_enabled(void);
void* nw_interface_query_lqm(void);
void* nw_interface_set_active(void);
void* nw_interface_shallow_compare(void);
void* nw_interface_subtype_get_description(void);
void* nw_interface_supports_ack_priority(void);
void* nw_interface_supports_carrier_aggregation(void);
void* nw_interface_supports_tx_start(void);
void* nw_interface_type_get_description(void);
void* nw_interface_type_to_functional_type(void);
#endif // DARLING

NW_RETURNS_RETAINED nw_interface_t NW_NULLABLE nw_interface_create_with_index(uint32_t interface_index) NW_AVAILABLE_2018;

uint32_t nw_interface_get_index(nw_interface_t NW_NON_NULL interface) NW_AVAILABLE_2018;

#endif // _NW_INTERFACE_H_
