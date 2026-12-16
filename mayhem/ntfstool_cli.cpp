// ntfstool's command-line front end for the image-reading commands, as in Sources/main.cpp
// (same parse_options and dispatch calls) minus what has no Linux equivalent: the Windows crash
// handler and the administrator check (an image file needs no raw-device rights). Commands that
// need live devices, ntdll decompression or Windows crypto are not built, nor reparse/usn.dump/
// usn.analyze/extract: they locate files with MFT::record_from_path, which relies on Windows
// std::filesystem::path semantics ("\\$Extend\\$Reparse" is not an absolute path on Linux).
#include <Windows.h>
#include "options.h"
#include "Commands/commands.h"
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
	std::shared_ptr<Options> opts = parse_options(argc, argv);
	if (opts->show_usage) {
		commands::help::dispatch(opts);
		return 0;
	}
	try {
		if (opts->command == "bitlocker.fve") commands::bitlocker::fve::dispatch(opts);
		else if (opts->command == "bitlocker.info") commands::bitlocker::info::dispatch(opts);
		else if (opts->command == "gpt") commands::gpt::dispatch(opts);
		else if (opts->command == "logfile.dump") commands::logfile::dispatch(opts);
		else if (opts->command == "mbr") commands::mbr::dispatch(opts);
		else if (opts->command == "mft.btree") commands::mft::btree::dispatch(opts);
		else if (opts->command == "mft.dump") commands::mft::dump::dispatch(opts);
		else if (opts->command == "mft.record") commands::mft::record::dispatch(opts);
		else if (opts->command == "shadow") commands::shadow::dispatch(opts);
		else if (opts->command == "streams") commands::streams::dispatch(opts);
		else if (opts->command == "undelete") commands::undelete::dispatch(opts);
		else if (opts->command == "vbr") commands::vbr::dispatch(opts);
		else if (opts->command == "" || opts->command == "help") commands::help::dispatch(opts);
		else throw std::logic_error("Unknown command '" + opts->command + "'");
	} catch (const std::exception& e) {
		std::cerr << e.what() << std::endl << std::endl;
		opts->subcommand = "";
		commands::help::dispatch(opts);
	}
	return 0;
}
