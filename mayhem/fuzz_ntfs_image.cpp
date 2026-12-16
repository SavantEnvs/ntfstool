// libFuzzer harness: the input is a raw disk or volume image, as given to ntfstool's
// `image=<file>` option. from_image() decides between a single-volume image (NTFS/FAT boot
// sector) and a partitioned disk (MBR/EBR/GPT), then every NTFS volume's MFT records,
// fixups, data runs and directory indexes are parsed (ntfs_walk.h).
#include "ntfs_walk.h"
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
	const char* tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/ntfs_image_XXXXXX";
	int fd = mkstemp(&tmpl[0]);
	if (fd < 0) abort();
	close(fd);
	g_path = tmpl;
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	// The image file is rewritten for every input, so each run sees only this input.
	FILE* f = fopen(g_path.c_str(), "wb");
	if (!f) abort();
	if (size && fwrite(data, 1, size, f) != size) abort();
	fclose(f);
	ntfs_walk::walk(g_path, ntfs_walk::Visitor{});
	return 0;
}
