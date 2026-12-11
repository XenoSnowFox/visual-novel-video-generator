
#include "zip.h"

#include "storage/ZipArchive.hpp"
#include "storage/ZipArchiveMode.hpp"

namespace vnvg::storage {

ZipArchive::ZipArchive(const std::filesystem::path aPath) : mPath(aPath) {}

ZipArchive::~ZipArchive() {}

bool ZipArchive::exists() const { return std::filesystem::exists(mPath); }

ZipArchiveError ZipArchive::create(bool aOverwriteExisting) {

  if (!aOverwriteExisting && this->exists()) {
    return ZipArchiveError::ARCHIVE_ALREADY_EXISTS;
  }

  struct ::zip_t *zip =
      zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
               ZipArchiveMode::WRITE);
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }
  zip_close(zip);

  return ZipArchiveError::NONE;
}

ZipArchiveError ZipArchive::writeEntry(const std::string &arEntryKey,
                                       const void *apBuffer,
                                       std::size_t aSize) {
  ZipArchiveTransaction transaction(this->mPath);
  return transaction.writeEntry(arEntryKey, apBuffer, aSize);
}

ZipArchiveError ZipArchive::readEntry(const std::string &arEntryKey,
                                      std::stringstream &out_stream) {
  ZipArchiveTransaction transaction(this->mPath);
  return transaction.readEntry(arEntryKey, out_stream);
}

ZipArchiveError ZipArchive::deleteEntry(const std::string &arEntryKey) {
  ZipArchiveTransaction transaction(this->mPath);
  return transaction.deleteEntry(arEntryKey);
}

ZipArchiveError ZipArchive::transaction(
    std::function<ZipArchiveError(ZipArchiveTransaction &)> aCallback) {
  ZipArchiveTransaction transaction(this->mPath);
  return aCallback(transaction);
}

} // namespace vnvg::storage
