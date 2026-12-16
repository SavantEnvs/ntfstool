// Functional check of ntfstool's image parsing: prints what the library reads from an image
// (volumes, MFT record names, sizes, directory index entries) so test.sh can diff it against
// a golden listing.
#include "ntfs_walk.h"
#include <iostream>

int main(int argc, char** argv)
{
	if (argc != 2) { std::cerr << "usage: ntfs_selftest <image>" << std::endl; return 2; }
	ntfs_walk::Visitor v;
	v.disk = [](std::shared_ptr<Disk> d) {
		std::cout << "disk virtual=" << d->is_virtual() << " volumes=" << d->volumes().size() << std::endl;
	};
	v.volume = [](std::shared_ptr<Volume> vol) {
		std::cout << "volume offset=" << vol->offset() << " fs=" << vol->filesystem() << std::endl;
	};
	v.record = [](ULONG64 n, std::shared_ptr<MFTRecord> rec) {
		if (!MFTRecord::is_valid(rec->header())) return;
		std::cout << "record " << n << " name=" << utils::strings::to_utf8(rec->filename())
			<< " size=" << rec->datasize();
		for (auto& s : rec->ads_names()) std::cout << " ads=" << s;
		std::cout << std::endl;
		if (rec->header()->flag & MFT_RECORD_IS_DIRECTORY) {
			for (auto& e : rec->index())
				std::cout << "  entry " << e->record_number() << " " << utils::strings::to_utf8(e->name()) << std::endl;
		}
	};
	ntfs_walk::walk(argv[1], v);
	return 0;
}
