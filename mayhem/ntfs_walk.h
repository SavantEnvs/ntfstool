// Shared by the fuzz harness and the selftest: open a disk/volume image file the way
// ntfstool's `image=<file>` option does (core::win::disks::from_image), then, on every NTFS
// volume, run the MFT-record operations its mft.record / mft.btree / mft.dump / streams
// commands perform: record lookup (fixups), file name, $DATA size and contents (data runs),
// alternate stream names and the directory index B-tree.
#pragma once
#include <Windows.h>
#include "Drive/disk.h"
#include "Drive/volume.h"
#include "NTFS/ntfs_explorer.h"
#include "NTFS/ntfs_mft.h"
#include "NTFS/ntfs_mft_record.h"
#include "Utils/utils.h"
#include <functional>
#include <memory>
#include <string>

namespace ntfs_walk {

struct Visitor {
	std::function<void(std::shared_ptr<Disk>)> disk;
	std::function<void(std::shared_ptr<Volume>)> volume;
	std::function<void(ULONG64, std::shared_ptr<MFTRecord>)> record;
};

// Records visited per NTFS volume: the system files ($MFT .. $Extend, 0..11) plus the first
// user records, enough to reach attribute lists, indexes and non-resident data on small images.
static const ULONG64 kRecords = 32;
static const ULONG64 kMaxDataBytes = 1 << 20;

static inline void walk(const std::string& image, const Visitor& v)
{
	std::shared_ptr<Disk> disk = core::win::disks::from_image(image);
	if (disk == nullptr) return;
	if (v.disk) v.disk(disk);
	for (std::shared_ptr<Volume> vol : disk->volumes()) {
		if (v.volume) v.volume(vol);
		if (vol->filesystem() != "NTFS") continue;
		std::shared_ptr<NTFSExplorer> explorer = std::make_shared<NTFSExplorer>(vol);
		std::shared_ptr<MFT> mft = explorer->mft();
		if (mft == nullptr || mft->record() == nullptr) continue;
		for (ULONG64 n = 0; n < kRecords; n++) {
			std::shared_ptr<MFTRecord> rec = mft->record_from_number(n);
			if (rec == nullptr) continue;
			if (v.record) v.record(n, rec);
			if (!MFTRecord::is_valid(rec->header())) continue;
			rec->filename();
			rec->ads_names();
			ULONG64 size = rec->datasize();
			if (size > 0 && size <= kMaxDataBytes) rec->data();
			if (rec->header()->flag & MFT_RECORD_IS_DIRECTORY) rec->index();
		}
	}
}

}  // namespace ntfs_walk
