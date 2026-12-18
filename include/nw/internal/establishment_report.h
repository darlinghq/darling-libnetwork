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

#ifndef _NW_INTERNAL_ESTABLISHMENT_REPORT_H_
#define _NW_INTERNAL_ESTABLISHMENT_REPORT_H_

#include <nw/base.h>
#include <nw/establishment_report.h>

struct darling_nw_establishment_metrics {
	uint64_t duration_ms;
	uint64_t attempt_after_ms;
	uint64_t resolution_ms;
	uint64_t tcp_ms;
	uint64_t tls_ms;
	uint32_t previous_attempt_count;
	uint32_t endpoint_count;
	bool connected_tcp;
	bool connected_tls;
};

@interface _NW_CONCRETE(nw_resolution_report) {
@public
	uint64_t duration_ms;
	uint32_t endpoint_count;
	nw_endpoint_t successful_endpoint;
	nw_endpoint_t preferred_endpoint;
}
@end

@interface _NW_CONCRETE(nw_establishment_report) {
@public
	struct darling_nw_establishment_metrics metrics;
	nw_resolution_report_t resolution;
}
@end

__attribute__((visibility("hidden"))) NW_RETURNS_RETAINED
nw_establishment_report_t darling_nw_establishment_report_create(
	const struct darling_nw_establishment_metrics *metrics,
	nw_endpoint_t successful_endpoint, nw_endpoint_t preferred_endpoint);

#endif // _NW_INTERNAL_ESTABLISHMENT_REPORT_H_
