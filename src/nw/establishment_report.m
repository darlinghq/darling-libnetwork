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

#include <nw/internal/establishment_report.h>
#include <nw/internal/stubs.h>

@implementation _NW_CONCRETE_IMPL(nw_resolution_report)
- (void)dealloc {
	[(id)successful_endpoint release];
	[(id)preferred_endpoint release];
	[super dealloc];
}
@end

@implementation _NW_CONCRETE_IMPL(nw_establishment_report)

DARLING_NW_CLASS_STUB;

- (void)dealloc {
	[(id)resolution release];
	[super dealloc];
}

@end

nw_establishment_report_t darling_nw_establishment_report_create(
	const struct darling_nw_establishment_metrics *metrics,
	nw_endpoint_t successful_endpoint, nw_endpoint_t preferred_endpoint) {
	NWConcrete_nw_establishment_report *report = [NWConcrete_nw_establishment_report new];
	report->metrics = *metrics;
	if (metrics->endpoint_count != 0 && successful_endpoint && preferred_endpoint) {
		NWConcrete_nw_resolution_report *resolution = [NWConcrete_nw_resolution_report new];
		resolution->duration_ms = metrics->resolution_ms;
		resolution->endpoint_count = metrics->endpoint_count;
		resolution->successful_endpoint = (nw_endpoint_t)[(id)successful_endpoint retain];
		resolution->preferred_endpoint = (nw_endpoint_t)[(id)preferred_endpoint retain];
		report->resolution = (nw_resolution_report_t)resolution;
	}
	return (nw_establishment_report_t)report;
}

uint64_t nw_establishment_report_get_duration_milliseconds(nw_establishment_report_t report) {
	return ((NWConcrete_nw_establishment_report *)report)->metrics.duration_ms;
}

uint64_t nw_establishment_report_get_attempt_started_after_milliseconds(nw_establishment_report_t report) {
	return ((NWConcrete_nw_establishment_report *)report)->metrics.attempt_after_ms;
}

uint32_t nw_establishment_report_get_previous_attempt_count(nw_establishment_report_t report) {
	return ((NWConcrete_nw_establishment_report *)report)->metrics.previous_attempt_count;
}

// Reports from the direct connection engine have no proxy stage.
bool nw_establishment_report_get_proxy_configured(nw_establishment_report_t report) { return false; }
bool nw_establishment_report_get_used_proxy(nw_establishment_report_t report) { return false; }
nw_endpoint_t nw_establishment_report_copy_proxy_endpoint(nw_establishment_report_t report) { return NULL; }

uint64_t nw_resolution_report_get_milliseconds(nw_resolution_report_t report) {
	return ((NWConcrete_nw_resolution_report *)report)->duration_ms;
}

uint32_t nw_resolution_report_get_endpoint_count(nw_resolution_report_t report) {
	return ((NWConcrete_nw_resolution_report *)report)->endpoint_count;
}

nw_report_resolution_source_t nw_resolution_report_get_source(nw_resolution_report_t report) {
	return nw_report_resolution_source_query;
}

nw_report_resolution_protocol_t nw_resolution_report_get_protocol(nw_resolution_report_t report) {
	// getaddrinfo supplies addresses without revealing the DNS transport.
	return nw_report_resolution_protocol_unknown;
}

nw_endpoint_t nw_resolution_report_copy_successful_endpoint(nw_resolution_report_t report) {
	return (nw_endpoint_t)[(id)((NWConcrete_nw_resolution_report *)report)->successful_endpoint retain];
}

nw_endpoint_t nw_resolution_report_copy_preferred_endpoint(nw_resolution_report_t report) {
	return (nw_endpoint_t)[(id)((NWConcrete_nw_resolution_report *)report)->preferred_endpoint retain];
}

void nw_establishment_report_enumerate_protocols(nw_establishment_report_t report,
	nw_report_protocol_enumerator_t block) {
	const struct darling_nw_establishment_metrics *metrics = &((NWConcrete_nw_establishment_report *)report)->metrics;
	if (metrics->connected_tcp) {
		nw_protocol_definition_t definition = nw_protocol_copy_tcp_definition();
		bool proceed = block(definition, metrics->tcp_ms, metrics->tcp_ms);
		[(id)definition release];
		if (!proceed)
			return;
	}
	if (metrics->connected_tls) {
		nw_protocol_definition_t definition = nw_protocol_copy_tls_definition();
		block(definition, metrics->tls_ms, 0);
		[(id)definition release];
	}
}

void nw_establishment_report_enumerate_resolutions(nw_establishment_report_t report,
	nw_report_resolution_enumerator_t block) {
	nw_resolution_report_t resolution = ((NWConcrete_nw_establishment_report *)report)->resolution;
	if (resolution) {
		NWConcrete_nw_resolution_report *entry = (NWConcrete_nw_resolution_report *)resolution;
		block(nw_resolution_report_get_source(resolution), entry->duration_ms,
			entry->endpoint_count, entry->successful_endpoint, entry->preferred_endpoint);
	}
}

void nw_establishment_report_enumerate_resolution_reports(nw_establishment_report_t report,
	nw_report_resolution_report_enumerator_t block) {
	nw_resolution_report_t resolution = ((NWConcrete_nw_establishment_report *)report)->resolution;
	if (resolution)
		block(resolution);
}

DARLING_NW_STUB(nw_establishment_report_copy_dictionary);
DARLING_NW_STUB(nw_establishment_report_create_from_dictionary);
DARLING_NW_STUB(nw_establishment_report_get_flow_started_after_milliseconds);
DARLING_NW_STUB(nw_establishment_report_get_resolution_started_after_milliseconds);
