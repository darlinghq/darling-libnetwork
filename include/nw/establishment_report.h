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

#ifndef _NW_ESTABLISHMENT_REPORT_H_
#define _NW_ESTABLISHMENT_REPORT_H_

#include <nw/base.h>
#include <nw/endpoint.h>
#include <nw/protocol.h>

_NW_OPAQUE(nw_establishment_report);
// how a name was resolved while a connection was established (macOS 11)
_NW_OPAQUE(nw_resolution_report);

typedef _NW_ENUM(uint32_t, nw_report_resolution_source_t) {
	nw_report_resolution_source_query = 1,
	nw_report_resolution_source_cache = 2,
	nw_report_resolution_source_expired_cache = 3,
};

typedef _NW_ENUM(uint32_t, nw_report_resolution_protocol_t) {
	nw_report_resolution_protocol_unknown = 0,
	nw_report_resolution_protocol_udp = 1,
	nw_report_resolution_protocol_tcp = 2,
	nw_report_resolution_protocol_tls = 3,
	nw_report_resolution_protocol_https = 4,
};

uint64_t nw_establishment_report_get_duration_milliseconds(nw_establishment_report_t NW_NON_NULL report);
uint64_t nw_establishment_report_get_attempt_started_after_milliseconds(nw_establishment_report_t NW_NON_NULL report);
uint32_t nw_establishment_report_get_previous_attempt_count(nw_establishment_report_t NW_NON_NULL report);
bool nw_establishment_report_get_proxy_configured(nw_establishment_report_t NW_NON_NULL report);
bool nw_establishment_report_get_used_proxy(nw_establishment_report_t NW_NON_NULL report);
NW_RETURNS_RETAINED nw_endpoint_t NW_NULLABLE nw_establishment_report_copy_proxy_endpoint(nw_establishment_report_t NW_NON_NULL report);

uint64_t nw_resolution_report_get_milliseconds(nw_resolution_report_t NW_NON_NULL report);
uint32_t nw_resolution_report_get_endpoint_count(nw_resolution_report_t NW_NON_NULL report);
nw_report_resolution_source_t nw_resolution_report_get_source(nw_resolution_report_t NW_NON_NULL report);
nw_report_resolution_protocol_t nw_resolution_report_get_protocol(nw_resolution_report_t NW_NON_NULL report);
NW_RETURNS_RETAINED nw_endpoint_t NW_NON_NULL nw_resolution_report_copy_successful_endpoint(nw_resolution_report_t NW_NON_NULL report);
NW_RETURNS_RETAINED nw_endpoint_t NW_NON_NULL nw_resolution_report_copy_preferred_endpoint(nw_resolution_report_t NW_NON_NULL report);

#ifdef __BLOCKS__
typedef void (^nw_establishment_report_access_block_t)(nw_establishment_report_t NW_NULLABLE report);
typedef bool (^nw_report_resolution_report_enumerator_t)(nw_resolution_report_t NW_NON_NULL report);
typedef bool (^nw_report_resolution_enumerator_t)(nw_report_resolution_source_t source,
	uint64_t milliseconds, uint32_t endpoint_count,
	nw_endpoint_t NW_NON_NULL successful_endpoint, nw_endpoint_t NW_NON_NULL preferred_endpoint);
typedef bool (^nw_report_protocol_enumerator_t)(nw_protocol_definition_t NW_NON_NULL protocol,
	uint64_t handshake_milliseconds, uint64_t handshake_rtt_milliseconds);

void nw_establishment_report_enumerate_protocols(nw_establishment_report_t NW_NON_NULL report,
	nw_report_protocol_enumerator_t NW_NON_NULL enumerate_block);
void nw_establishment_report_enumerate_resolutions(nw_establishment_report_t NW_NON_NULL report,
	nw_report_resolution_enumerator_t NW_NON_NULL enumerate_block);
void nw_establishment_report_enumerate_resolution_reports(nw_establishment_report_t NW_NON_NULL report,
	nw_report_resolution_report_enumerator_t NW_NON_NULL enumerate_block);
#endif

// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_establishment_report_copy_dictionary(void);
void* nw_establishment_report_create_from_dictionary(void);
void* nw_establishment_report_get_flow_started_after_milliseconds(void);
void* nw_establishment_report_get_resolution_started_after_milliseconds(void);
#endif // DARLING

#endif // _NW_ESTABLISHMENT_REPORT_H_
