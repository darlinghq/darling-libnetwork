#include <dlfcn.h>
#include <nw/data_transfer_report.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
	int failures = 0;

	if (NW_ALL_PATHS != UINT32_MAX) {
		fprintf(stderr, "FAIL: NW_ALL_PATHS=%u expected %u\n", NW_ALL_PATHS, UINT32_MAX);
		failures++;
	}
	if (nw_data_transfer_report_all_paths != UINT32_MAX) {
		fprintf(stderr, "FAIL: nw_data_transfer_report_all_paths=%u expected %u\n",
			nw_data_transfer_report_all_paths, UINT32_MAX);
		failures++;
	}

	const char *lib_path = "/usr/lib/libnetwork.dylib";
	void *lib_h = dlopen(lib_path, RTLD_NOW | RTLD_FIRST);
	if (!lib_h) {
		fprintf(stderr, "FAIL: dlopen %s: %s\n", lib_path, dlerror());
		return 1;
	}
	const uint32_t *lib_sym = (const uint32_t *)dlsym(lib_h, "_nw_data_transfer_report_all_paths");
	if (!lib_sym || *lib_sym != UINT32_MAX) {
		fprintf(stderr, "FAIL: _nw_data_transfer_report_all_paths missing or wrong in libnetwork.dylib\n");
		failures++;
	}

	const char *fw_path = "/System/Library/Frameworks/Network.framework/Versions/A/Network";
	void *fw_h = dlopen(fw_path, RTLD_NOW);
	if (!fw_h) {
		fprintf(stderr, "FAIL: dlopen %s: %s\n", fw_path, dlerror());
		return 1;
	}
	const uint32_t *fw_sym = (const uint32_t *)dlsym(fw_h, "_nw_data_transfer_report_all_paths");
	if (!fw_sym || *fw_sym != UINT32_MAX) {
		fprintf(stderr, "FAIL: _nw_data_transfer_report_all_paths missing or wrong via Network.framework\n");
		failures++;
	}

	if (failures != 0)
		return 1;
	printf("PASS: nw_data_transfer_report_all_paths\n");
	return 0;
}
